/* ReUnix project code; not part of original Research Unix V7.
 * Converts a 32-bit little-endian IA-32 ELF executable into a Research Unix V7
 * / V7/x86 a.out executable (magic 0407 or 0410). */

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ELF_MAGIC0 0x7fU
#define ELF_MAGIC1 'E'
#define ELF_MAGIC2 'L'
#define ELF_MAGIC3 'F'
#define ELF_CLASS_32 1U
#define ELF_DATA_LSB 1U
#define ELF_TYPE_EXEC 2U
#define ELF_MACHINE_386 3U
#define ELF_PT_LOAD 1U
#define ELF_PF_WRITE 2U

#define V7_AOUT_MAGIC_OMAGIC 0407U
#define V7_AOUT_MAGIC_NMAGIC 0410U
#define V7_PAGE_SIZE 4096U

struct elf32_header {
    uint8_t e_ident[16];
    uint16_t e_type;
    uint16_t e_machine;
    uint32_t e_version;
    uint32_t e_entry;
    uint32_t e_phoff;
    uint32_t e_shoff;
    uint32_t e_flags;
    uint16_t e_ehsize;
    uint16_t e_phentsize;
    uint16_t e_phnum;
    uint16_t e_shentsize;
    uint16_t e_shnum;
    uint16_t e_shstrndx;
};

struct elf32_program_header {
    uint32_t p_type;
    uint32_t p_offset;
    uint32_t p_vaddr;
    uint32_t p_paddr;
    uint32_t p_filesz;
    uint32_t p_memsz;
    uint32_t p_flags;
    uint32_t p_align;
};

struct v7_aout_header {
    uint32_t a_magic;
    uint32_t a_text;
    uint32_t a_data;
    uint32_t a_bss;
    uint32_t a_syms;
    uint32_t a_entry;
    uint32_t a_trsize;
    uint32_t a_drsize;
};

static uint16_t read_u16_le(const uint8_t *buffer)
{
    return (uint16_t)((uint16_t)buffer[0] | ((uint16_t)buffer[1] << 8));
}

static uint32_t read_u32_le(const uint8_t *buffer)
{
    return (uint32_t)buffer[0] | ((uint32_t)buffer[1] << 8) |
           ((uint32_t)buffer[2] << 16) | ((uint32_t)buffer[3] << 24);
}

static void write_u32_le(uint8_t *buffer, uint32_t value)
{
    buffer[0] = (uint8_t)(value & 0xffU);
    buffer[1] = (uint8_t)((value >> 8) & 0xffU);
    buffer[2] = (uint8_t)((value >> 16) & 0xffU);
    buffer[3] = (uint8_t)((value >> 24) & 0xffU);
}

static uint32_t align_up(uint32_t value, uint32_t alignment)
{
    uint32_t mask = alignment - 1U;
    return (value + mask) & ~mask;
}

static int read_entire_file(const char *path, uint8_t **out_bytes, size_t *out_size)
{
    FILE *file = fopen(path, "rb");
    long file_size;
    uint8_t *bytes;
    size_t read_count;

    if (file == NULL) {
        fprintf(stderr, "elf2aout: cannot open '%s': %s\n", path, strerror(errno));
        return -1;
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return -1;
    }
    file_size = ftell(file);
    if (file_size < 0 || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return -1;
    }
    bytes = malloc((size_t)file_size > 0 ? (size_t)file_size : 1U);
    if (bytes == NULL) {
        fclose(file);
        return -1;
    }
    read_count = fread(bytes, 1U, (size_t)file_size, file);
    fclose(file);
    if (read_count != (size_t)file_size) {
        free(bytes);
        return -1;
    }
    *out_bytes = bytes;
    *out_size = (size_t)file_size;
    return 0;
}

static int parse_elf_header(const uint8_t *bytes, size_t size, struct elf32_header *header)
{
    if (size < 52U) {
        fprintf(stderr, "elf2aout: input file too small for ELF32 header\n");
        return -1;
    }
    memcpy(header->e_ident, bytes, 16U);
    if (header->e_ident[0] != ELF_MAGIC0 || header->e_ident[1] != ELF_MAGIC1 ||
        header->e_ident[2] != ELF_MAGIC2 || header->e_ident[3] != ELF_MAGIC3) {
        fprintf(stderr, "elf2aout: invalid ELF magic\n");
        return -1;
    }
    if (header->e_ident[4] != ELF_CLASS_32 || header->e_ident[5] != ELF_DATA_LSB) {
        fprintf(stderr, "elf2aout: expected 32-bit little-endian ELF\n");
        return -1;
    }
    header->e_type = read_u16_le(bytes + 16);
    header->e_machine = read_u16_le(bytes + 18);
    header->e_version = read_u32_le(bytes + 20);
    header->e_entry = read_u32_le(bytes + 24);
    header->e_phoff = read_u32_le(bytes + 28);
    header->e_shoff = read_u32_le(bytes + 32);
    header->e_flags = read_u32_le(bytes + 36);
    header->e_ehsize = read_u16_le(bytes + 40);
    header->e_phentsize = read_u16_le(bytes + 42);
    header->e_phnum = read_u16_le(bytes + 44);
    header->e_shentsize = read_u16_le(bytes + 46);
    header->e_shnum = read_u16_le(bytes + 48);
    header->e_shstrndx = read_u16_le(bytes + 50);

    if (header->e_type != ELF_TYPE_EXEC || header->e_machine != ELF_MACHINE_386) {
        fprintf(stderr, "elf2aout: expected IA-32 ET_EXEC executable\n");
        return -1;
    }
    if (header->e_phentsize < 32U || header->e_phnum == 0U) {
        fprintf(stderr, "elf2aout: missing program headers\n");
        return -1;
    }
    return 0;
}

static void parse_program_header(const uint8_t *bytes, struct elf32_program_header *phdr)
{
    phdr->p_type = read_u32_le(bytes + 0);
    phdr->p_offset = read_u32_le(bytes + 4);
    phdr->p_vaddr = read_u32_le(bytes + 8);
    phdr->p_paddr = read_u32_le(bytes + 12);
    phdr->p_filesz = read_u32_le(bytes + 16);
    phdr->p_memsz = read_u32_le(bytes + 20);
    phdr->p_flags = read_u32_le(bytes + 24);
    phdr->p_align = read_u32_le(bytes + 28);
}

static void print_usage(void)
{
    fprintf(stderr, "Usage: elf2aout [--magic 0407|0410] <input.elf> <output.aout>\n");
}

int main(int argc, char **argv)
{
    uint32_t target_magic = V7_AOUT_MAGIC_OMAGIC;
    const char *input_path = NULL;
    const char *output_path = NULL;
    uint8_t *elf_bytes = NULL;
    size_t elf_size = 0;
    struct elf32_header elf_hdr;
    struct elf32_program_header load_segments[4];
    uint32_t load_count = 0;
    uint32_t text_size = 0;
    uint32_t data_size = 0;
    uint32_t bss_size = 0;
    uint32_t entry_offset = 0;
    uint8_t *text_buf = NULL;
    uint8_t *data_buf = NULL;
    uint8_t out_header[32];
    FILE *out_file;
    int arg_index;

    for (arg_index = 1; arg_index < argc; arg_index++) {
        if (strcmp(argv[arg_index], "--magic") == 0) {
            if (arg_index + 1 >= argc) {
                print_usage();
                return 1;
            }
            arg_index++;
            if (strcmp(argv[arg_index], "0407") == 0) {
                target_magic = V7_AOUT_MAGIC_OMAGIC;
            } else if (strcmp(argv[arg_index], "0410") == 0) {
                target_magic = V7_AOUT_MAGIC_NMAGIC;
            } else {
                fprintf(stderr, "elf2aout: unsupported magic '%s'\n", argv[arg_index]);
                return 1;
            }
        } else if (input_path == NULL) {
            input_path = argv[arg_index];
        } else if (output_path == NULL) {
            output_path = argv[arg_index];
        } else {
            print_usage();
            return 1;
        }
    }

    if (input_path == NULL || output_path == NULL) {
        print_usage();
        return 1;
    }

    if (read_entire_file(input_path, &elf_bytes, &elf_size) != 0) {
        return 1;
    }
    if (parse_elf_header(elf_bytes, elf_size, &elf_hdr) != 0) {
        free(elf_bytes);
        return 1;
    }

    for (uint32_t index = 0; index < elf_hdr.e_phnum; index++) {
        size_t phdr_offset = (size_t)elf_hdr.e_phoff + (size_t)index * elf_hdr.e_phentsize;
        struct elf32_program_header phdr;

        if (phdr_offset + 32U > elf_size) {
            fprintf(stderr, "elf2aout: truncated program header\n");
            free(elf_bytes);
            return 1;
        }
        parse_program_header(elf_bytes + phdr_offset, &phdr);
        if (phdr.p_type == ELF_PT_LOAD) {
            if (phdr.p_offset + phdr.p_filesz > elf_size) {
                fprintf(stderr, "elf2aout: truncated PT_LOAD segment\n");
                free(elf_bytes);
                return 1;
            }
            if (load_count < 4U) {
                load_segments[load_count++] = phdr;
            } else {
                fprintf(stderr, "elf2aout: too many PT_LOAD segments\n");
                free(elf_bytes);
                return 1;
            }
        }
    }

    if (load_count == 0U) {
        fprintf(stderr, "elf2aout: no PT_LOAD segments found\n");
        free(elf_bytes);
        return 1;
    }

    /* Sort PT_LOAD segments by virtual address. */
    for (uint32_t i = 0; i < load_count; i++) {
        for (uint32_t j = i + 1U; j < load_count; j++) {
            if (load_segments[j].p_vaddr < load_segments[i].p_vaddr) {
                struct elf32_program_header tmp = load_segments[i];
                load_segments[i] = load_segments[j];
                load_segments[j] = tmp;
            }
        }
    }

    entry_offset = elf_hdr.e_entry - load_segments[0].p_vaddr;

    if (target_magic == V7_AOUT_MAGIC_NMAGIC) {
        /* 0410: Read-only page-aligned text + writable data/bss. */
        if (load_count == 1U) {
            text_size = align_up(load_segments[0].p_filesz, V7_PAGE_SIZE);
            data_size = 0U;
            bss_size = load_segments[0].p_memsz > load_segments[0].p_filesz
                           ? load_segments[0].p_memsz - load_segments[0].p_filesz
                           : 0U;
            text_buf = calloc(1U, text_size > 0U ? text_size : 1U);
            if (text_buf == NULL) {
                free(elf_bytes);
                return 1;
            }
            memcpy(text_buf, elf_bytes + load_segments[0].p_offset, load_segments[0].p_filesz);
        } else {
            uint32_t base_vaddr = load_segments[0].p_vaddr;
            uint32_t data_vaddr = load_segments[1].p_vaddr;
            uint32_t last_end = load_segments[load_count - 1U].p_vaddr +
                                load_segments[load_count - 1U].p_filesz;
            uint32_t last_mem_end = load_segments[load_count - 1U].p_vaddr +
                                    load_segments[load_count - 1U].p_memsz;

            if (data_vaddr < base_vaddr + load_segments[0].p_filesz) {
                fprintf(stderr, "elf2aout: overlapping text and data segments\n");
                free(elf_bytes);
                return 1;
            }
            text_size = align_up(data_vaddr - base_vaddr, V7_PAGE_SIZE);
            if (text_size != data_vaddr - base_vaddr) {
                fprintf(stderr, "elf2aout: 0410 data segment vaddr 0x%x must be page-aligned relative to text 0x%x\n",
                        data_vaddr, base_vaddr);
                free(elf_bytes);
                return 1;
            }
            data_size = last_end - data_vaddr;
            bss_size = last_mem_end > last_end ? last_mem_end - last_end : 0U;

            text_buf = calloc(1U, text_size > 0U ? text_size : 1U);
            data_buf = calloc(1U, data_size > 0U ? data_size : 1U);
            if (text_buf == NULL || data_buf == NULL) {
                free(text_buf);
                free(data_buf);
                free(elf_bytes);
                return 1;
            }
            memcpy(text_buf, elf_bytes + load_segments[0].p_offset, load_segments[0].p_filesz);
            for (uint32_t index = 1U; index < load_count; index++) {
                uint32_t offset_in_data = load_segments[index].p_vaddr - data_vaddr;
                memcpy(data_buf + offset_in_data,
                       elf_bytes + load_segments[index].p_offset,
                       load_segments[index].p_filesz);
            }
        }
    } else {
        /* 0407: Combined writable image starting at load_segments[0].p_vaddr. */
        uint32_t base_vaddr = load_segments[0].p_vaddr;
        uint32_t max_file_end = 0U;
        uint32_t max_mem_end = 0U;

        for (uint32_t index = 0; index < load_count; index++) {
            uint32_t seg_file_end = (load_segments[index].p_vaddr - base_vaddr) +
                                    load_segments[index].p_filesz;
            uint32_t seg_mem_end = (load_segments[index].p_vaddr - base_vaddr) +
                                   load_segments[index].p_memsz;
            if (seg_file_end > max_file_end) {
                max_file_end = seg_file_end;
            }
            if (seg_mem_end > max_mem_end) {
                max_mem_end = seg_mem_end;
            }
        }

        text_size = 0U;
        data_size = max_file_end;
        bss_size = max_mem_end > max_file_end ? max_mem_end - max_file_end : 0U;
        data_buf = calloc(1U, data_size > 0U ? data_size : 1U);
        if (data_buf == NULL) {
            free(elf_bytes);
            return 1;
        }
        for (uint32_t index = 0; index < load_count; index++) {
            uint32_t offset_in_image = load_segments[index].p_vaddr - base_vaddr;
            memcpy(data_buf + offset_in_image,
                   elf_bytes + load_segments[index].p_offset,
                   load_segments[index].p_filesz);
        }
    }

    memset(out_header, 0, sizeof(out_header));
    write_u32_le(out_header + 0, target_magic);
    write_u32_le(out_header + 4, text_size);
    write_u32_le(out_header + 8, data_size);
    write_u32_le(out_header + 12, bss_size);
    write_u32_le(out_header + 16, 0U);
    write_u32_le(out_header + 20, entry_offset);
    write_u32_le(out_header + 24, 0U);
    write_u32_le(out_header + 28, 0U);

    out_file = fopen(output_path, "wb");
    if (out_file == NULL) {
        fprintf(stderr, "elf2aout: cannot create '%s': %s\n", output_path, strerror(errno));
        free(text_buf);
        free(data_buf);
        free(elf_bytes);
        return 1;
    }

    if (fwrite(out_header, 1U, sizeof(out_header), out_file) != sizeof(out_header) ||
        (text_size > 0U && fwrite(text_buf, 1U, text_size, out_file) != text_size) ||
        (data_size > 0U && fwrite(data_buf, 1U, data_size, out_file) != data_size)) {
        fprintf(stderr, "elf2aout: write error on '%s'\n", output_path);
        fclose(out_file);
        free(text_buf);
        free(data_buf);
        free(elf_bytes);
        return 1;
    }

    if (target_magic == V7_AOUT_MAGIC_NMAGIC) {
        /* Nordier V7/x86 stage-2 boot reads past 32+text+data when loading
         * 512-byte sectors; pad to a 512-byte boundary plus one extra sector. */
        size_t written = sizeof(out_header) + text_size + data_size;
        size_t padded = ((written + 511U) & ~511U) + 512U;
        uint8_t zero = 0U;
        for (size_t pad = written; pad < padded; pad++) {
            fwrite(&zero, 1U, 1U, out_file);
        }
    }

    fclose(out_file);
    free(text_buf);
    free(data_buf);
    free(elf_bytes);
    return 0;
}
