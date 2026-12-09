/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Native True Unix package manifest & registry manager (/usr/bin/upkg).
 * Inspired by OpenIndiana IPS (pkg5) without illumos dependencies.
 */

#include "v7_sys.h"

#define UPKG_DB_PATH "/tmp/upkg.db"
#define MAX_PKGS     16

struct upkg_entry {
	int used;
	char name[24];
	char version[16];
	int32_t size;
	char path[64];
};

static struct upkg_entry pkgs[MAX_PKGS];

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
	return (n == (int)sizeof(pkgs)) ? 0 : 0;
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

int main(int argc, char **argv)
{
	int i;

	if (argc < 2) {
		put_str(2, "usage: upkg <install|list|verify|remove> ...\n");
		return 1;
	}
	load_db();

	if (streq(argv[1], "install")) {
		struct v7_stat st;
		int free_slot = -1;

		if (argc < 5) {
			put_str(2, "usage: upkg install <name> <version> <file>\n");
			return 1;
		}
		if (v7_stat(argv[4], &st) < 0) {
			put_str(2, "upkg: file not found\n");
			return 1;
		}
		for (i = 0; i < MAX_PKGS; i++) {
			if (pkgs[i].used && streq(pkgs[i].name, argv[2])) {
				put_str(2, "upkg: already installed\n");
				return 1;
			}
			if (!pkgs[i].used && free_slot < 0)
				free_slot = i;
		}
		if (free_slot < 0) {
			put_str(2, "upkg: registry full\n");
			return 1;
		}
		pkgs[free_slot].used = 1;
		copy_str(pkgs[free_slot].name, argv[2], (int)sizeof(pkgs[free_slot].name));
		copy_str(pkgs[free_slot].version, argv[3], (int)sizeof(pkgs[free_slot].version));
		pkgs[free_slot].size = st.st_size;
		copy_str(pkgs[free_slot].path, argv[4], (int)sizeof(pkgs[free_slot].path));
		if (save_db() < 0)
			return 1;
		put_str(1, "UPKG_INSTALLED ");
		put_str(1, argv[2]);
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
		struct v7_stat st;

		if (argc < 3)
			return 1;
		for (i = 0; i < MAX_PKGS; i++) {
			if (pkgs[i].used && streq(pkgs[i].name, argv[2])) {
				if (v7_stat(pkgs[i].path, &st) < 0 ||
				    st.st_size != pkgs[i].size) {
					put_str(2, "UPKG_VERIFY_FAIL ");
					put_str(2, argv[2]);
					put_str(2, "\n");
					return 1;
				}
				put_str(1, "UPKG_VERIFY_OK ");
				put_str(1, argv[2]);
				put_str(1, "\n");
				return 0;
			}
		}
		return 1;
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

	put_str(2, "upkg: unknown subcommand\n");
	return 1;
}
