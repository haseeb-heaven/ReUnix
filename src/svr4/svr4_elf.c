/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "reunix/svr4_elf.h"

#include <string.h>

#define ELF32_EHDR_SIZE 52U
#define ELF32_PHDR_SIZE 32U

static uint16_t read_le16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t read_le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static bool range_ok(size_t total, uint32_t offset, uint32_t size)
{
    uint64_t end = (uint64_t)offset + (uint64_t)size;
    return end <= (uint64_t)total;
}

reunix_elf_err reunix_elf32_parse(const uint8_t *image, size_t len,
                                  reunix_elf32_plan *out_plan)
{
    uint16_t e_type;
    uint16_t e_machine;
    uint32_t e_version;
    uint32_t e_entry;
    uint32_t e_phoff;
    uint16_t e_phentsize;
    uint16_t e_phnum;
    uint32_t i;

    if (image == NULL || out_plan == NULL)
        return REUNIX_ELF_ERR_NULL;
    memset(out_plan, 0, sizeof(*out_plan));

    if (len < ELF32_EHDR_SIZE)
        return REUNIX_ELF_ERR_TOO_SMALL;

    if (image[0] != 0x7FU || image[1] != (uint8_t)'E' ||
        image[2] != (uint8_t)'L' || image[3] != (uint8_t)'F') {
        return REUNIX_ELF_ERR_BAD_MAGIC;
    }

    /* Require ELF32 (class 1), little-endian (data 1), EV_CURRENT (version 1). */
    if (image[4] != 1U || image[5] != 1U || image[6] != 1U)
        return REUNIX_ELF_ERR_UNSUPPORTED;

    e_type = read_le16(image + 16);
    e_machine = read_le16(image + 18);
    e_version = read_le32(image + 20);
    e_entry = read_le32(image + 24);
    e_phoff = read_le32(image + 28);
    e_phentsize = read_le16(image + 42);
    e_phnum = read_le16(image + 44);

    if ((e_type != REUNIX_ET_EXEC && e_type != REUNIX_ET_DYN) ||
        e_machine != REUNIX_EM_386 || e_version != 1U) {
        return REUNIX_ELF_ERR_UNSUPPORTED;
    }

    if (e_phnum == 0U || e_phentsize < ELF32_PHDR_SIZE ||
        !range_ok(len, e_phoff, (uint32_t)e_phnum * (uint32_t)e_phentsize)) {
        return REUNIX_ELF_ERR_BAD_PHDR;
    }

    out_plan->type = e_type;
    out_plan->entry = e_entry;

    for (i = 0U; i < e_phnum; i++) {
        const uint8_t *ph = image + e_phoff + (size_t)i * (size_t)e_phentsize;
        uint32_t p_type = read_le32(ph + 0);
        uint32_t p_offset = read_le32(ph + 4);
        uint32_t p_vaddr = read_le32(ph + 8);
        uint32_t p_filesz = read_le32(ph + 16);
        uint32_t p_memsz = read_le32(ph + 20);
        uint32_t p_flags = read_le32(ph + 24);
        uint32_t p_align = read_le32(ph + 28);

        if (p_type == REUNIX_PT_LOAD) {
            reunix_elf32_seg *seg;

            if (p_memsz < p_filesz || !range_ok(len, p_offset, p_filesz))
                return REUNIX_ELF_ERR_BAD_PHDR;
            if (p_align > 1U && ((p_offset ^ p_vaddr) & (p_align - 1U)) != 0U)
                return REUNIX_ELF_ERR_BAD_PHDR;
            if (out_plan->load_count >= REUNIX_ELF_MAX_LOAD_SEGS)
                return REUNIX_ELF_ERR_TOO_MANY_SEGS;

            seg = &out_plan->loads[out_plan->load_count++];
            seg->offset = p_offset;
            seg->vaddr = p_vaddr;
            seg->filesz = p_filesz;
            seg->memsz = p_memsz;
            seg->flags = p_flags;
            seg->align = p_align;
        } else if (p_type == REUNIX_PT_INTERP) {
            size_t copy_len;

            if (p_filesz == 0U || p_filesz >= REUNIX_ELF_INTERP_MAX ||
                !range_ok(len, p_offset, p_filesz)) {
                return REUNIX_ELF_ERR_BAD_PHDR;
            }
            copy_len = (size_t)p_filesz;
            memcpy(out_plan->interp, image + p_offset, copy_len);
            out_plan->interp[copy_len] = '\0';
            out_plan->has_interp = true;
        } else if (p_type == REUNIX_PT_DYNAMIC) {
            out_plan->has_dynamic = true;
            out_plan->dynamic_vaddr = p_vaddr;
            out_plan->dynamic_memsz = p_memsz;
        }
    }

    if (out_plan->load_count == 0U)
        return REUNIX_ELF_ERR_BAD_PHDR;

    return REUNIX_ELF_OK;
}
