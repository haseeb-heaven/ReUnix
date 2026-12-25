/* ReUnix project code; not part of original Research Unix V7. */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "test_harness.h"

#ifndef REUNIX_ELF2AOUT_BIN
#define REUNIX_ELF2AOUT_BIN "./elf2aout"
#endif

#ifndef REUNIX_TEST_OUTPUT_DIR
#define REUNIX_TEST_OUTPUT_DIR "."
#endif

static void write_u16_le(uint8_t *buf, uint16_t val)
{
    buf[0] = (uint8_t)(val & 0xffU);
    buf[1] = (uint8_t)((val >> 8) & 0xffU);
}

static void write_u32_le(uint8_t *buf, uint32_t val)
{
    buf[0] = (uint8_t)(val & 0xffU);
    buf[1] = (uint8_t)((val >> 8) & 0xffU);
    buf[2] = (uint8_t)((val >> 16) & 0xffU);
    buf[3] = (uint8_t)((val >> 24) & 0xffU);
}

static uint32_t read_u32_le(const uint8_t *buf)
{
    return (uint32_t)buf[0] | ((uint32_t)buf[1] << 8) |
           ((uint32_t)buf[2] << 16) | ((uint32_t)buf[3] << 24);
}

static void create_synthetic_elf32(const char *path)
{
    uint8_t image[8192];
    FILE *file;

    memset(image, 0, sizeof(image));
    /* ELF32 header (52 bytes) */
    image[0] = 0x7f;
    image[1] = 'E';
    image[2] = 'L';
    image[3] = 'F';
    image[4] = 1; /* ELFCLASS32 */
    image[5] = 1; /* ELFDATA2LSB */
    image[6] = 1; /* EV_CURRENT */
    write_u16_le(image + 16, 2U);          /* ET_EXEC */
    write_u16_le(image + 18, 3U);          /* EM_386 */
    write_u32_le(image + 20, 1U);          /* EV_CURRENT */
    write_u32_le(image + 24, 0x7fc00000U); /* e_entry */
    write_u32_le(image + 28, 52U);         /* e_phoff */
    write_u16_le(image + 40, 52U);         /* e_ehsize */
    write_u16_le(image + 42, 32U);         /* e_phentsize */
    write_u16_le(image + 44, 2U);          /* e_phnum */

    /* PT_LOAD #0: text at 0x7fc00000, file offset 0x100, size 16 */
    write_u32_le(image + 52 + 0, 1U);
    write_u32_le(image + 52 + 4, 0x100U);
    write_u32_le(image + 52 + 8, 0x7fc00000U);
    write_u32_le(image + 52 + 12, 0x7fc00000U);
    write_u32_le(image + 52 + 16, 16U);
    write_u32_le(image + 52 + 20, 16U);
    write_u32_le(image + 52 + 24, 5U);
    write_u32_le(image + 52 + 28, 4096U);

    /* PT_LOAD #1: data+bss at 0x7fc01000, file offset 0x1000, filesz 8, memsz 72 */
    write_u32_le(image + 84 + 0, 1U);
    write_u32_le(image + 84 + 4, 0x1000U);
    write_u32_le(image + 84 + 8, 0x7fc01000U);
    write_u32_le(image + 84 + 12, 0x7fc01000U);
    write_u32_le(image + 84 + 16, 8U);
    write_u32_le(image + 84 + 20, 72U);
    write_u32_le(image + 84 + 24, 6U);
    write_u32_le(image + 84 + 28, 4096U);

    image[0x100] = 0x90U; /* nop */
    image[0x1000] = 0x42U;

    file = fopen(path, "wb");
    UDE_CHECK(file != NULL);
    if (file != NULL) {
        fwrite(image, 1U, sizeof(image), file);
        fclose(file);
    }
}

static void copy_from_template(const char *src, const char *dst, size_t limit,
                               long offset, const uint8_t *patch, size_t patch_len)
{
    uint8_t buffer[8192];
    FILE *in = fopen(src, "rb");
    size_t total = 0;
    FILE *out;

    UDE_CHECK(in != NULL);
    if (in == NULL) {
        return;
    }
    total = fread(buffer, 1U, sizeof(buffer), in);
    fclose(in);
    if (limit > 0U && limit < total) {
        total = limit;
    }
    if (offset >= 0 && patch != NULL) {
        for (size_t i = 0; i < patch_len && (size_t)offset + i < total; i++) {
            buffer[(size_t)offset + i] = patch[i];
        }
    }
    out = fopen(dst, "wb");
    UDE_CHECK(out != NULL);
    if (out != NULL) {
        fwrite(buffer, 1U, total, out);
        fclose(out);
    }
}

static void patch_u32(const char *src, const char *dst, long offset, uint32_t value)
{
    uint8_t bytes[4];
    write_u32_le(bytes, value);
    copy_from_template(src, dst, 0U, offset, bytes, sizeof(bytes));
}

static void patch_u16(const char *src, const char *dst, long offset, uint16_t value)
{
    uint8_t bytes[2];
    write_u16_le(bytes, value);
    copy_from_template(src, dst, 0U, offset, bytes, sizeof(bytes));
}

static void test_error_paths(const char *elf_path, const char *tiny_path,
                             const char *out_path, const char *only_path)
{
    char command[2560];
    char variant[1024];

    snprintf(command, sizeof(command), "\"%s\" >/dev/null 2>&1", REUNIX_ELF2AOUT_BIN);
    UDE_CHECK(system(command) != 0);
    snprintf(command, sizeof(command), "\"%s\" --magic >/dev/null 2>&1", REUNIX_ELF2AOUT_BIN);
    UDE_CHECK(system(command) != 0);
    snprintf(command, sizeof(command), "\"%s\" --magic 0999 \"%s\" \"%s\" >/dev/null 2>&1",
             REUNIX_ELF2AOUT_BIN, elf_path, out_path);
    UDE_CHECK(system(command) != 0);
    snprintf(command, sizeof(command), "\"%s\" \"%s\" \"%s\" extra >/dev/null 2>&1",
             REUNIX_ELF2AOUT_BIN, elf_path, out_path);
    UDE_CHECK(system(command) != 0);
    snprintf(command, sizeof(command), "\"%s\" \"%s/missing-input.elf\" \"%s\" >/dev/null 2>&1",
             REUNIX_ELF2AOUT_BIN, REUNIX_TEST_OUTPUT_DIR, out_path);
    UDE_CHECK(system(command) != 0);

    snprintf(command, sizeof(command), "\"%s\" \"%s\" \"%s\" >/dev/null 2>&1",
             REUNIX_ELF2AOUT_BIN, tiny_path, out_path);
    UDE_CHECK(system(command) != 0);

    snprintf(variant, sizeof(variant), "%s/error-magic.elf", REUNIX_TEST_OUTPUT_DIR);
    copy_from_template(elf_path, variant, 0U, 0, (const uint8_t *)"XXXX", 4U);
    snprintf(command, sizeof(command), "\"%s\" \"%s\" \"%s\" >/dev/null 2>&1",
             REUNIX_ELF2AOUT_BIN, variant, out_path);
    UDE_CHECK(system(command) != 0);

    snprintf(variant, sizeof(variant), "%s/error-class.elf", REUNIX_TEST_OUTPUT_DIR);
    copy_from_template(elf_path, variant, 0U, 4, (const uint8_t *)"\x02", 1U);
    snprintf(command, sizeof(command), "\"%s\" \"%s\" \"%s\" >/dev/null 2>&1",
             REUNIX_ELF2AOUT_BIN, variant, out_path);
    UDE_CHECK(system(command) != 0);

    snprintf(variant, sizeof(variant), "%s/error-type.elf", REUNIX_TEST_OUTPUT_DIR);
    patch_u16(elf_path, variant, 16, 1U);
    snprintf(command, sizeof(command), "\"%s\" \"%s\" \"%s\" >/dev/null 2>&1",
             REUNIX_ELF2AOUT_BIN, variant, out_path);
    UDE_CHECK(system(command) != 0);

    snprintf(variant, sizeof(variant), "%s/error-machine.elf", REUNIX_TEST_OUTPUT_DIR);
    patch_u16(elf_path, variant, 18, 62U);
    snprintf(command, sizeof(command), "\"%s\" \"%s\" \"%s\" >/dev/null 2>&1",
             REUNIX_ELF2AOUT_BIN, variant, out_path);
    UDE_CHECK(system(command) != 0);

    snprintf(variant, sizeof(variant), "%s/error-phentsize.elf", REUNIX_TEST_OUTPUT_DIR);
    patch_u16(elf_path, variant, 42, 0U);
    snprintf(command, sizeof(command), "\"%s\" \"%s\" \"%s\" >/dev/null 2>&1",
             REUNIX_ELF2AOUT_BIN, variant, out_path);
    UDE_CHECK(system(command) != 0);

    snprintf(variant, sizeof(variant), "%s/error-phoff.elf", REUNIX_TEST_OUTPUT_DIR);
    patch_u32(elf_path, variant, 28, 0x1ff8U);
    snprintf(command, sizeof(command), "\"%s\" \"%s\" \"%s\" >/dev/null 2>&1",
             REUNIX_ELF2AOUT_BIN, variant, out_path);
    UDE_CHECK(system(command) != 0);

    snprintf(variant, sizeof(variant), "%s/error-filesz.elf", REUNIX_TEST_OUTPUT_DIR);
    patch_u32(elf_path, variant, 52 + 16, 0x3000U);
    snprintf(command, sizeof(command), "\"%s\" \"%s\" \"%s\" >/dev/null 2>&1",
             REUNIX_ELF2AOUT_BIN, variant, out_path);
    UDE_CHECK(system(command) != 0);

    snprintf(variant, sizeof(variant), "%s/error-no-load.elf", REUNIX_TEST_OUTPUT_DIR);
    patch_u32(elf_path, variant, 52, 0U);
    patch_u32(variant, variant, 84, 0U);
    snprintf(command, sizeof(command), "\"%s\" \"%s\" \"%s\" >/dev/null 2>&1",
             REUNIX_ELF2AOUT_BIN, variant, out_path);
    UDE_CHECK(system(command) != 0);

    snprintf(variant, sizeof(variant), "%s/error-too-many.elf", REUNIX_TEST_OUTPUT_DIR);
    copy_from_template(elf_path, variant, 0U, -1, NULL, 0U);
    patch_u16(variant, variant, 44, 5U);
    patch_u32(variant, variant, 116, 1U);
    patch_u32(variant, variant, 148, 1U);
    patch_u32(variant, variant, 180, 1U);
    snprintf(command, sizeof(command), "\"%s\" \"%s\" \"%s\" >/dev/null 2>&1",
             REUNIX_ELF2AOUT_BIN, variant, out_path);
    UDE_CHECK(system(command) != 0);

    /* Single-PT_LOAD 0410 image exercises the single-segment path and bss. */
    patch_u16(elf_path, only_path, 44, 1U);
    patch_u32(only_path, only_path, 52 + 20, 80U);
    snprintf(command, sizeof(command), "\"%s\" --magic 0410 \"%s\" \"%s\" >/dev/null 2>&1",
             REUNIX_ELF2AOUT_BIN, only_path, out_path);
    UDE_CHECK(system(command) == 0);
}

int main(void)
{
    char elf_path[1024];
    char out_0410[1024];
    char out_0407[1024];
    char command[2560];
    uint8_t header[32];
    FILE *file;

    snprintf(elf_path, sizeof(elf_path), "%s/synthetic_test.elf", REUNIX_TEST_OUTPUT_DIR);
    snprintf(out_0410, sizeof(out_0410), "%s/synthetic_0410.aout", REUNIX_TEST_OUTPUT_DIR);
    snprintf(out_0407, sizeof(out_0407), "%s/synthetic_0407.aout", REUNIX_TEST_OUTPUT_DIR);

    create_synthetic_elf32(elf_path);

    snprintf(command, sizeof(command), "\"%s\" --magic 0410 \"%s\" \"%s\"",
             REUNIX_ELF2AOUT_BIN, elf_path, out_0410);
    UDE_CHECK_EQUAL_INT(0, system(command));

    file = fopen(out_0410, "rb");
    UDE_CHECK(file != NULL);
    if (file != NULL) {
        UDE_CHECK_EQUAL_INT(32, (int)fread(header, 1U, 32U, file));
        fclose(file);
        UDE_CHECK_EQUAL_INT(0410, (int)read_u32_le(header + 0));
        UDE_CHECK_EQUAL_INT(4096, (int)read_u32_le(header + 4));
        UDE_CHECK_EQUAL_INT(8, (int)read_u32_le(header + 8));
        UDE_CHECK_EQUAL_INT(64, (int)read_u32_le(header + 12));
        UDE_CHECK_EQUAL_INT(0, (int)read_u32_le(header + 20));
    }

    snprintf(command, sizeof(command), "\"%s\" --magic 0407 \"%s\" \"%s\"",
             REUNIX_ELF2AOUT_BIN, elf_path, out_0407);
    UDE_CHECK_EQUAL_INT(0, system(command));

    file = fopen(out_0407, "rb");
    UDE_CHECK(file != NULL);
    if (file != NULL) {
        UDE_CHECK_EQUAL_INT(32, (int)fread(header, 1U, 32U, file));
        fclose(file);
        UDE_CHECK_EQUAL_INT(0407, (int)read_u32_le(header + 0));
        UDE_CHECK_EQUAL_INT(0, (int)read_u32_le(header + 4));
        UDE_CHECK_EQUAL_INT(4096 + 8, (int)read_u32_le(header + 8));
        UDE_CHECK_EQUAL_INT(64, (int)read_u32_le(header + 12));
    }

    {
        char tiny_path[1024];
        char single_path[1024];
        char error_out[1024];
        uint8_t tiny[20];

        memset(tiny, 0, sizeof(tiny));
        snprintf(tiny_path, sizeof(tiny_path), "%s/tiny.elf", REUNIX_TEST_OUTPUT_DIR);
        file = fopen(tiny_path, "wb");
        UDE_CHECK(file != NULL);
        if (file != NULL) {
            fwrite(tiny, 1U, sizeof(tiny), file);
            fclose(file);
        }
        snprintf(single_path, sizeof(single_path), "%s/single-load.elf", REUNIX_TEST_OUTPUT_DIR);
        snprintf(error_out, sizeof(error_out), "%s/error.aout", REUNIX_TEST_OUTPUT_DIR);
        test_error_paths(elf_path, tiny_path, error_out, single_path);
    }

    return ude_test_finish("elf2aout");
}
