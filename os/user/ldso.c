/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Minimal native IA-32 ELF32 dynamic linker (/usr/lib/ld.so.1) for ReUnix.
 * Bootstrapped by kernel PT_INTERP at 0x00401000 with aux block at 0x00400000.
 */

#include "v7_dl.h"
#include "v7_sys.h"

char **environ = 0;

#define RTLD_INFO_ADDR  0x00400000U
#define RTLD_MAGIC      0x52544c44U
#define LD_PT_LOAD      1U
#define LD_PT_DYNAMIC   2U
#define LD_DT_NULL      0
#define LD_DT_NEEDED    1
#define LD_DT_PLTRELSZ  2
#define LD_DT_STRTAB    5
#define LD_DT_SYMTAB    6
#define LD_DT_REL       17
#define LD_DT_RELSZ     18
#define LD_DT_JMPREL    23

#define LD_R_386_32        1U
#define LD_R_386_PC32      2U
#define LD_R_386_GLOB_DAT  6U
#define LD_R_386_JMP_SLOT  7U

struct k_rtld_info {
	uint32_t magic;
	uint32_t entry;
	uint32_t phdr;
	uint32_t phnum;
};

struct ld_phdr {
	uint32_t p_type;
	uint32_t p_offset;
	uint32_t p_vaddr;
	uint32_t p_paddr;
	uint32_t p_filesz;
	uint32_t p_memsz;
	uint32_t p_flags;
	uint32_t p_align;
};

struct ld_dyn {
	int32_t  d_tag;
	uint32_t d_val;
};

struct ld_sym {
	uint32_t st_name;
	uint32_t st_value;
	uint32_t st_size;
	uint8_t  st_info;
	uint8_t  st_other;
	uint16_t st_shndx;
};

struct ld_rel {
	uint32_t r_offset;
	uint32_t r_info;
};

static void build_lib_path(char *dst, const char *soname, uint32_t max_len)
{
	static const char prefix[] = "/usr/lib/";
	uint32_t i = 0;
	uint32_t j = 0;

	if (soname[0] == '/') {
		while (soname[j] && i + 1 < max_len)
			dst[i++] = soname[j++];
		dst[i] = '\0';
		return;
	}
	while (prefix[j] && i + 1 < max_len)
		dst[i++] = prefix[j++];
	j = 0;
	while (soname[j] && i + 1 < max_len)
		dst[i++] = soname[j++];
	dst[i] = '\0';
}

static void resolve_relocs(const struct ld_rel *rels, uint32_t relsz,
    const struct ld_sym *symtab, const char *strtab,
    void *handles[], int nhandles)
{
	uint32_t count = relsz / sizeof(struct ld_rel);
	uint32_t i;

	for (i = 0; i < count; i++) {
		uint32_t type = rels[i].r_info & 0xffU;
		uint32_t sym_idx = rels[i].r_info >> 8;
		uint32_t *where = (uint32_t *)rels[i].r_offset;
		const char *name;
		void *sym_addr = NULL;
		int h;

		if (sym_idx == 0 || symtab == NULL || strtab == NULL)
			continue;
		name = strtab + symtab[sym_idx].st_name;
		for (h = 0; h < nhandles; h++) {
			sym_addr = v7_dlsym(handles[h], name);
			if (sym_addr != NULL)
				break;
		}
		if (sym_addr == NULL)
			continue;
		if (type == LD_R_386_32)
			*where += (uint32_t)sym_addr;
		else if (type == LD_R_386_PC32)
			*where += (uint32_t)sym_addr - (uint32_t)where;
		else if (type == LD_R_386_GLOB_DAT || type == LD_R_386_JMP_SLOT)
			*where = (uint32_t)sym_addr;
	}
}

uint32_t ld_bootstrap(void *sp)
{
	const struct k_rtld_info *info = (const struct k_rtld_info *)RTLD_INFO_ADDR;
	const struct ld_phdr *phdrs;
	const struct ld_dyn *dyn = NULL;
	const struct ld_sym *symtab = NULL;
	const char *strtab = NULL;
	const struct ld_rel *rel = NULL;
	uint32_t relsz = 0;
	const struct ld_rel *jmprel = NULL;
	uint32_t pltrelsz = 0;
	void *handles[8];
	int nhandles = 0;
	uint32_t i;

	(void)sp;
	if (info->magic != RTLD_MAGIC)
		v7_exit(127);

	phdrs = (const struct ld_phdr *)info->phdr;
	for (i = 0; i < info->phnum; i++) {
		if (phdrs[i].p_type == LD_PT_DYNAMIC) {
			dyn = (const struct ld_dyn *)phdrs[i].p_vaddr;
			break;
		}
	}
	if (dyn == NULL)
		return info->entry;

	for (i = 0; dyn[i].d_tag != LD_DT_NULL; i++) {
		if (dyn[i].d_tag == LD_DT_SYMTAB)
			symtab = (const struct ld_sym *)dyn[i].d_val;
		else if (dyn[i].d_tag == LD_DT_STRTAB)
			strtab = (const char *)dyn[i].d_val;
		else if (dyn[i].d_tag == LD_DT_REL)
			rel = (const struct ld_rel *)dyn[i].d_val;
		else if (dyn[i].d_tag == LD_DT_RELSZ)
			relsz = dyn[i].d_val;
		else if (dyn[i].d_tag == LD_DT_JMPREL)
			jmprel = (const struct ld_rel *)dyn[i].d_val;
		else if (dyn[i].d_tag == LD_DT_PLTRELSZ)
			pltrelsz = dyn[i].d_val;
	}

	if (strtab != NULL) {
		for (i = 0; dyn[i].d_tag != LD_DT_NULL; i++) {
			if (dyn[i].d_tag == LD_DT_NEEDED && nhandles < 8) {
				char path[64];
				void *h;
				build_lib_path(path, strtab + dyn[i].d_val, sizeof(path));
				h = v7_dlopen(path);
				if (h == NULL)
					v7_exit(127);
				handles[nhandles++] = h;
			}
		}
	}

	if (rel != NULL && relsz > 0)
		resolve_relocs(rel, relsz, symtab, strtab, handles, nhandles);
	if (jmprel != NULL && pltrelsz > 0)
		resolve_relocs(jmprel, pltrelsz, symtab, strtab, handles, nhandles);

	return info->entry;
}
