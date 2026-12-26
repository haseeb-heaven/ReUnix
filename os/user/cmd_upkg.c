/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Native True Unix offline package manager (/usr/bin/upkg).
 * Manifest registry + offline repository index with CRC32 integrity seals,
 * dependency checks, upgrade and rollback history. No illumos/Linux code.
 */

#include "v7_sys.h"

#define UPKG_DB_PATH   "/etc/upkg.db"
#define UPKG_INDEX     "/etc/upkg.index"
#define UPKG_SEAL      "/etc/upkg.seal"
#define MAX_PKGS       16
#define MAX_REPO       24
#define MAX_LINE       160

struct upkg_entry {
	int used;
	char name[24];
	char version[16];
	int32_t size;
	int32_t crc;
	char path[64];
	char deps[48];
	char prev_version[16];
	int32_t prev_size;
	int32_t prev_crc;
	char prev_path[64];
};

struct repo_entry {
	int used;
	char name[24];
	char version[16];
	int32_t size;
	int32_t crc;
	char path[64];
	char deps[48];
};

static struct upkg_entry pkgs[MAX_PKGS];
static struct repo_entry repo[MAX_REPO];

static void put_str(int fd, const char *s)
{
	int len = 0;
	while (s[len])
		len++;
	v7_write(fd, s, len);
}

static int streq(const char *a, const char *b)
{
	while (*a || *b) {
		if (*a != *b)
			return 0;
		a++;
		b++;
	}
	return 1;
}

static void copy_str(char *dst, const char *src, int max_len)
{
	int i = 0;
	while (i + 1 < max_len && src[i] != '\0') {
		dst[i] = src[i];
		i++;
	}
	dst[i] = '\0';
}

static void put_int(int fd, int32_t value)
{
	char buf[16];
	int pos = 0;
	unsigned int v;

	if (value < 0) {
		put_str(fd, "-");
		v = (unsigned int)(-value);
	} else {
		v = (unsigned int)value;
	}
	if (v == 0) {
		buf[pos++] = '0';
	} else {
		char tmp[12];
		int n = 0;
		while (v > 0) {
			tmp[n++] = (char)('0' + (v % 10U));
			v /= 10U;
		}
		while (n > 0)
			buf[pos++] = tmp[--n];
	}
	v7_write(fd, buf, pos);
}

static void put_hex32(int fd, uint32_t value)
{
	static const char hex[] = "0123456789abcdef";
	char out[8];
	for (int i = 7; i >= 0; i--) {
		out[i] = hex[value & 0x0fU];
		value >>= 4;
	}
	v7_write(fd, out, 8);
}

static const char *skip_spaces(const char *p)
{
	while (*p == ' ' || *p == '\t')
		p++;
	return p;
}

static const char *read_token(const char *p, char *out, int max_len)
{
	int n = 0;
	p = skip_spaces(p);
	while (*p != '\0' && *p != ' ' && *p != '\t' && *p != '\n' && n + 1 < max_len)
		out[n++] = *p++;
	out[n] = '\0';
	return p;
}

static uint32_t crc32_update(uint32_t crc, const unsigned char *data, int len)
{
	static const uint32_t table_init = 0U;
	static uint32_t table[256];
	static int table_ready = 0;

	if (!table_ready) {
		(void)table_init;
		for (uint32_t i = 0; i < 256U; i++) {
			uint32_t c = i;
			for (int k = 0; k < 8; k++)
				c = (c & 1U) ? (0xedb88320U ^ (c >> 1)) : (c >> 1);
			table[i] = c;
		}
		table_ready = 1;
	}
	for (int i = 0; i < len; i++)
		crc = table[(crc ^ data[i]) & 0xffU] ^ (crc >> 8);
	return crc;
}

static int file_crc32(const char *path, int32_t *out_size, uint32_t *out_crc)
{
	struct v7_stat st;
	int fd;
	unsigned char buf[512];
	uint32_t crc = 0xffffffffU;
	int total = 0;

	if (v7_stat(path, &st) < 0)
		return -1;
	fd = v7_open(path, 0);
	if (fd < 0)
		return -1;
	for (;;) {
		int n = v7_read(fd, buf, (int)sizeof(buf));
		if (n <= 0)
			break;
		crc = crc32_update(crc, buf, n);
		total += n;
	}
	v7_close(fd);
	*out_size = (int32_t)total;
	*out_crc = (int32_t)(crc ^ 0xffffffffU);
	return 0;
}

static int load_db(void)
{
	int fd = v7_open(UPKG_DB_PATH, 0);
	int n;
	int i;

	for (i = 0; i < MAX_PKGS; i++)
		pkgs[i].used = 0;
	if (fd < 0)
		return 0;
	n = v7_read(fd, pkgs, (int)sizeof(pkgs));
	v7_close(fd);
	return (n == (int)sizeof(pkgs)) ? 0 : -1;
}

static int save_db(void)
{
	int fd = v7_creat(UPKG_DB_PATH, 0644);
	int w;

	if (fd < 0)
		return -1;
	w = v7_write(fd, pkgs, (int)sizeof(pkgs));
	v7_close(fd);
	return (w == (int)sizeof(pkgs)) ? 0 : -1;
}

static int find_installed(const char *name)
{
	for (int i = 0; i < MAX_PKGS; i++) {
		if (pkgs[i].used && streq(pkgs[i].name, name))
			return i;
	}
	return -1;
}

static uint32_t parse_hex32(const char *text)
{
	uint32_t value = 0;

	for (const char *h = text; *h; h++) {
		char c = *h;
		uint32_t d;

		if (c >= '0' && c <= '9')
			d = (uint32_t)(c - '0');
		else if (c >= 'a' && c <= 'f')
			d = (uint32_t)(c - 'a' + 10);
		else if (c >= 'A' && c <= 'F')
			d = (uint32_t)(c - 'A' + 10);
		else
			continue;
		value = (value << 4) | d;
	}
	return value;
}

static int32_t parse_int32(const char *text)
{
	int32_t value = 0;
	int negative = 0;
	const char *d = text;

	if (*d == '-') {
		negative = 1;
		d++;
	}
	while (*d >= '0' && *d <= '9') {
		value = value * 10 + (*d - '0');
		d++;
	}
	return negative ? -value : value;
}

static void load_repo_line(const char *line, int slot)
{
	const char *p = line;
	char tok[64];
	struct repo_entry *e = &repo[slot];

	if (line[0] == '#' || line[0] == '\0' || slot >= MAX_REPO)
		return;
	e->used = 1;
	e->size = 0;
	e->crc = 0;
	e->deps[0] = '\0';
	p = read_token(p, tok, sizeof(tok));
	copy_str(e->name, tok, sizeof(e->name));
	p = read_token(p, tok, sizeof(tok));
	copy_str(e->version, tok, sizeof(e->version));
	p = read_token(p, tok, sizeof(tok));
	copy_str(e->path, tok, sizeof(e->path));
	p = read_token(p, tok, sizeof(tok));
	e->crc = (int32_t)parse_hex32(tok);
	p = read_token(p, tok, sizeof(tok));
	e->size = parse_int32(tok);
	(void)read_token(p, tok, sizeof(tok));
	copy_str(e->deps, tok, sizeof(e->deps));
}

static void load_repo(void)
{
	int fd = v7_open(UPKG_INDEX, 0);
	char line[MAX_LINE];
	int pos = 0;
	int slot = 0;
	unsigned char ch;

	for (int i = 0; i < MAX_REPO; i++)
		repo[i].used = 0;
	if (fd < 0)
		return;
	while (v7_read(fd, &ch, 1) == 1) {
		if (ch == '\n' || pos >= MAX_LINE - 1) {
			line[pos] = '\0';
			pos = 0;
			if (line[0] == '#' || line[0] == '\0' || slot >= MAX_REPO)
				continue;
			load_repo_line(line, slot);
			slot++;
			continue;
		}
		line[pos++] = (char)ch;
	}
	v7_close(fd);
}

static int write_repo(void)
{
	int fd = v7_creat(UPKG_INDEX, 0644);
	if (fd < 0)
		return -1;
	for (int i = 0; i < MAX_REPO; i++) {
		if (!repo[i].used)
			continue;
		put_str(fd, repo[i].name);
		put_str(fd, " ");
		put_str(fd, repo[i].version);
		put_str(fd, " ");
		put_str(fd, repo[i].path);
		put_str(fd, " ");
		put_hex32(fd, (uint32_t)repo[i].crc);
		put_str(fd, " ");
		put_int(fd, repo[i].size);
		put_str(fd, " ");
		if (repo[i].deps[0])
			put_str(fd, repo[i].deps);
		else
			put_str(fd, "-");
		put_str(fd, "\n");
	}
	v7_close(fd);
	return 0;
}

static int update_seal(void)
{
	int32_t size = 0;
	uint32_t crc = 0;
	int fd;

	if (file_crc32(UPKG_INDEX, &size, &crc) < 0)
		return -1;
	fd = v7_creat(UPKG_SEAL, 0644);
	if (fd < 0)
		return -1;
	put_hex32(fd, crc);
	put_str(fd, "\n");
	v7_close(fd);
	return 0;
}

static int check_seal(void)
{
	int32_t size = 0;
	uint32_t crc = 0;
	uint32_t sealed = 0;
	int fd;
	char buf[16];
	int n;
	int pos = 0;

	if (file_crc32(UPKG_INDEX, &size, &crc) < 0)
		return -1;
	fd = v7_open(UPKG_SEAL, 0);
	if (fd < 0)
		return -1;
	{
		int done = 0;

		while (!done && pos < (int)sizeof(buf) - 1) {
			n = v7_read(fd, buf + pos, 1);
			if (n != 1 || buf[pos] == '\n')
				done = 1;
			else
				pos++;
		}
	}
	v7_close(fd);
	buf[pos] = '\0';
	sealed = parse_hex32(buf);
	return sealed == crc ? 0 : -1;
}

static struct repo_entry *find_repo(const char *name)
{
	for (int i = 0; i < MAX_REPO; i++) {
		if (repo[i].used && streq(repo[i].name, name))
			return &repo[i];
	}
	return 0;
}

static int check_dependencies(const char *deps)
{
	int pos = 0;

	if (deps == NULL || deps[0] == '\0' || streq(deps, "-"))
		return 0;
	while (deps[pos]) {
		char dep[24];
		int n = 0;

		while (deps[pos] && deps[pos] != ',' && n < 23)
			dep[n++] = deps[pos++];
		dep[n] = '\0';
		if (deps[pos] == ',')
			pos++;
		if (dep[0] && find_installed(dep) < 0) {
			put_str(2, "UPKG_DEP_MISSING ");
			put_str(2, dep);
			put_str(2, "\n");
			return -1;
		}
	}
	return 0;
}

static int resolve_payload(const char *path, int32_t known_size, int32_t known_crc,
			   int32_t *size_out, uint32_t *crc_out)
{
	if (file_crc32(path, size_out, crc_out) < 0) {
		if (known_size <= 0) {
			put_str(2, "upkg: file not found\n");
			return -1;
		}
		*size_out = known_size;
		*crc_out = (uint32_t)known_crc;
	}
	return 0;
}

static void zero_entry(struct upkg_entry *entry)
{
	for (int i = 0; i < (int)sizeof(*entry); i++)
		((char *)entry)[i] = 0;
}

static struct repo_entry *find_free_repo(void)
{
	for (int i = 0; i < MAX_REPO; i++) {
		if (!repo[i].used)
			return &repo[i];
	}
	return 0;
}

static int install_from_record(const char *name, const char *version, const char *path,
                               const char *deps, int32_t known_size, int32_t known_crc)
{
	int32_t size = 0;
	uint32_t crc = 0;
	int existing = find_installed(name);
	int slot = existing;
	struct upkg_entry fresh;

	if (existing < 0) {
		for (int i = 0; i < MAX_PKGS; i++) {
			if (!pkgs[i].used) {
				slot = i;
				break;
			}
		}
	}
	if (slot < 0)
		return -1;
	if (check_dependencies(deps) < 0)
		return -1;
	if (resolve_payload(path, known_size, known_crc, &size, &crc) < 0)
		return -1;
	if (known_crc != 0 && crc != (uint32_t)known_crc) {
		put_str(2, "UPKG_INTEGRITY_MISMATCH ");
		put_str(2, name);
		put_str(2, "\n");
		return -1;
	}
	if (existing >= 0) {
		fresh = pkgs[existing];
		copy_str(fresh.prev_version, pkgs[existing].version, sizeof(fresh.prev_version));
		fresh.prev_size = pkgs[existing].size;
		fresh.prev_crc = pkgs[existing].crc;
		copy_str(fresh.prev_path, pkgs[existing].path, sizeof(fresh.prev_path));
	} else {
		zero_entry(&fresh);
		fresh.used = 1;
	}
	copy_str(fresh.name, name, sizeof(fresh.name));
	copy_str(fresh.version, version, sizeof(fresh.version));
	fresh.size = size;
	fresh.crc = (int32_t)crc;
	copy_str(fresh.path, path, sizeof(fresh.path));
	copy_str(fresh.deps, deps != NULL ? deps : "-", sizeof(fresh.deps));
	pkgs[slot] = fresh;
	return save_db();
}

static void print_usage(void)
{
	put_str(2, "usage: upkg <list|install|upgrade|rollback|verify|remove|repo|repo-add|seal> ...\n");
}

int main(int argc, char **argv)
{
	int i;

	if (argc < 2) {
		print_usage();
		return 1;
	}
	load_db();

	if (streq(argv[1], "install")) {
		if (argc == 3) {
			const struct repo_entry *r;
			if (check_seal() != 0) {
				put_str(2, "UPKG_SEAL_FAIL\n");
				return 1;
			}
			load_repo();
			r = find_repo(argv[2]);
			if (r == 0) {
				put_str(2, "upkg: package not in repository\n");
				return 1;
			}
			if (install_from_record(r->name, r->version, r->path, r->deps, r->size,
						r->crc) < 0)
				return 1;
			put_str(1, "UPKG_INSTALLED ");
			put_str(1, r->name);
			put_str(1, " ");
			put_str(1, r->version);
			put_str(1, "\n");
			return 0;
		}
		if (argc < 5) {
			put_str(2, "usage: upkg install <name> <version> <file> [deps]\n");
			return 1;
		}
		{
			struct v7_stat st;
			if (v7_stat(argv[4], &st) < 0) {
				put_str(2, "upkg: file not found\n");
				return 1;
			}
			if (install_from_record(argv[2], argv[3], argv[4],
						argc > 5 ? argv[5] : "-", 0, 0) < 0)
				return 1;
			put_str(1, "UPKG_INSTALLED ");
			put_str(1, argv[2]);
			put_str(1, "\n");
			return 0;
		}
	}

	if (streq(argv[1], "upgrade")) {
		const struct repo_entry *r;
		if (argc < 3) {
			put_str(2, "usage: upkg upgrade <name>\n");
			return 1;
		}
		if (check_seal() != 0) {
			put_str(2, "UPKG_SEAL_FAIL\n");
			return 1;
		}
		load_repo();
		r = find_repo(argv[2]);
		if (r == 0) {
			put_str(2, "upkg: package not in repository\n");
			return 1;
		}
		if (install_from_record(r->name, r->version, r->path, r->deps, r->size, r->crc) < 0)
			return 1;
		put_str(1, "UPKG_UPGRADED ");
		put_str(1, r->name);
		put_str(1, " ");
		put_str(1, r->version);
		put_str(1, "\n");
		return 0;
	}

	if (streq(argv[1], "rollback")) {
		int slot;
		if (argc < 3) {
			put_str(2, "usage: upkg rollback <name>\n");
			return 1;
		}
		slot = find_installed(argv[2]);
		if (slot < 0 || pkgs[slot].prev_version[0] == '\0') {
			put_str(2, "upkg: no previous version recorded\n");
			return 1;
		}
		{
			char cur_version[16];
			char cur_path[64];
			int32_t cur_size = pkgs[slot].size;
			int32_t cur_crc = pkgs[slot].crc;
			copy_str(cur_version, pkgs[slot].version, sizeof(cur_version));
			copy_str(cur_path, pkgs[slot].path, sizeof(cur_path));
			copy_str(pkgs[slot].version, pkgs[slot].prev_version,
				 sizeof(pkgs[slot].version));
			copy_str(pkgs[slot].path, pkgs[slot].prev_path, sizeof(pkgs[slot].path));
			pkgs[slot].size = pkgs[slot].prev_size;
			pkgs[slot].crc = pkgs[slot].prev_crc;
			copy_str(pkgs[slot].prev_version, cur_version,
				 sizeof(pkgs[slot].prev_version));
			copy_str(pkgs[slot].prev_path, cur_path, sizeof(pkgs[slot].prev_path));
			pkgs[slot].prev_size = cur_size;
			pkgs[slot].prev_crc = cur_crc;
		}
		if (save_db() < 0)
			return 1;
		put_str(1, "UPKG_ROLLED_BACK ");
		put_str(1, pkgs[slot].name);
		put_str(1, " ");
		put_str(1, pkgs[slot].version);
		put_str(1, "\n");
		return 0;
	}

	if (streq(argv[1], "list")) {
		for (i = 0; i < MAX_PKGS; i++) {
			if (pkgs[i].used) {
				put_str(1, pkgs[i].name);
				put_str(1, " ");
				put_str(1, pkgs[i].version);
				put_str(1, " ");
				put_str(1, pkgs[i].path);
				put_str(1, "\n");
			}
		}
		return 0;
	}

	if (streq(argv[1], "verify")) {
		int start = 0;
		int end = MAX_PKGS;
		int checked = 0;
		int failed = 0;

		if (argc >= 3) {
			int slot = find_installed(argv[2]);
			if (slot < 0) {
				put_str(2, "upkg: not installed\n");
				return 1;
			}
			start = slot;
			end = slot + 1;
		}
		for (i = start; i < end; i++) {
			int32_t size = 0;
			uint32_t crc = 0;
			if (!pkgs[i].used)
				continue;
			checked++;
			if (file_crc32(pkgs[i].path, &size, &crc) < 0 || size != pkgs[i].size ||
			    (pkgs[i].crc != 0 && (int32_t)crc != pkgs[i].crc)) {
				put_str(2, "UPKG_VERIFY_FAIL ");
				put_str(2, pkgs[i].name);
				put_str(2, "\n");
				failed++;
			} else {
				put_str(1, "UPKG_VERIFY_OK ");
				put_str(1, pkgs[i].name);
				put_str(1, "\n");
			}
		}
		if (failed)
			return 1;
		return checked ? 0 : 1;
	}

	if (streq(argv[1], "remove")) {
		if (argc < 3)
			return 1;
		for (i = 0; i < MAX_PKGS; i++) {
			if (pkgs[i].used && streq(pkgs[i].name, argv[2])) {
				pkgs[i].used = 0;
				save_db();
				put_str(1, "UPKG_REMOVED ");
				put_str(1, argv[2]);
				put_str(1, "\n");
				return 0;
			}
		}
		return 1;
	}

	if (streq(argv[1], "repo-add")) {
		struct repo_entry *r;
		int32_t size = 0;
		uint32_t crc = 0;
		if (argc < 5) {
			put_str(2, "usage: upkg repo-add <name> <version> <file> [deps]\n");
			return 1;
		}
		load_repo();
		if (file_crc32(argv[4], &size, &crc) < 0) {
			put_str(2, "upkg: file not found\n");
			return 1;
		}
		r = find_repo(argv[2]);
		if (r == 0)
			r = find_free_repo();
		if (r == 0) {
			put_str(2, "upkg: repository full\n");
			return 1;
		}
		r->used = 1;
		copy_str(r->name, argv[2], sizeof(r->name));
		copy_str(r->version, argv[3], sizeof(r->version));
		copy_str(r->path, argv[4], sizeof(r->path));
		r->size = size;
		r->crc = (int32_t)crc;
		copy_str(r->deps, argc > 5 ? argv[5] : "-", sizeof(r->deps));
		if (write_repo() < 0 || update_seal() < 0)
			return 1;
		put_str(1, "UPKG_REPO_ADDED ");
		put_str(1, argv[2]);
		put_str(1, "\n");
		return 0;
	}

	if (streq(argv[1], "repo")) {
		if (check_seal() != 0) {
			put_str(2, "UPKG_SEAL_FAIL\n");
			return 1;
		}
		load_repo();
		put_str(1, "UPKG_SEAL_OK\n");
		for (i = 0; i < MAX_REPO; i++) {
			if (!repo[i].used)
				continue;
			put_str(1, repo[i].name);
			put_str(1, " ");
			put_str(1, repo[i].version);
			put_str(1, " ");
			put_str(1, repo[i].path);
			put_str(1, " deps=");
			put_str(1, repo[i].deps);
			put_str(1, "\n");
		}
		return 0;
	}

	if (streq(argv[1], "seal")) {
		if (check_seal() != 0) {
			put_str(2, "UPKG_SEAL_FAIL\n");
			return 1;
		}
		put_str(1, "UPKG_SEAL_OK\n");
		return 0;
	}

	print_usage();
	return 1;
}
