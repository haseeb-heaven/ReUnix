/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#ifndef REUNIX_SVR4_ELF_H
#define REUNIX_SVR4_ELF_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define REUNIX_ELF_MAX_LOAD_SEGS 16
#define REUNIX_ELF_INTERP_MAX 128

#define REUNIX_ET_EXEC 2U
#define REUNIX_ET_DYN 3U
#define REUNIX_EM_386 3U

#define REUNIX_PT_LOAD 1U
#define REUNIX_PT_DYNAMIC 2U
#define REUNIX_PT_INTERP 3U

#define REUNIX_PF_X 0x1U
#define REUNIX_PF_W 0x2U
#define REUNIX_PF_R 0x4U

typedef enum reunix_elf_err {
    REUNIX_ELF_OK = 0,
    REUNIX_ELF_ERR_NULL = -1,
    REUNIX_ELF_ERR_TOO_SMALL = -2,
    REUNIX_ELF_ERR_BAD_MAGIC = -3,
    REUNIX_ELF_ERR_UNSUPPORTED = -4,
    REUNIX_ELF_ERR_BAD_PHDR = -5,
    REUNIX_ELF_ERR_TOO_MANY_SEGS = -6
} reunix_elf_err;

typedef struct reunix_elf32_seg {
    uint32_t offset;
    uint32_t vaddr;
    uint32_t filesz;
    uint32_t memsz;
    uint32_t flags;
    uint32_t align;
} reunix_elf32_seg;

typedef struct reunix_elf32_plan {
    uint16_t type;
    uint32_t entry;
    uint32_t load_count;
    reunix_elf32_seg loads[REUNIX_ELF_MAX_LOAD_SEGS];
    bool has_interp;
    char interp[REUNIX_ELF_INTERP_MAX];
    bool has_dynamic;
    uint32_t dynamic_vaddr;
    uint32_t dynamic_memsz;
} reunix_elf32_plan;

/**
 * Parse and validate an AT&T SVR4 IA-32 ELF32 executable or shared object.
 * Extracts loadable PT_LOAD segments, optional PT_INTERP dynamic linker path,
 * and optional PT_DYNAMIC address range without performing host memory I/O.
 */
reunix_elf_err reunix_elf32_parse(const uint8_t *image, size_t len,
                                  reunix_elf32_plan *out_plan);

#endif
