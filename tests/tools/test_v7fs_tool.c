/* ReUnix project code; not part of original Research Unix V7. */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "test_harness.h"

#ifndef REUNIX_V7FS_TOOL_BIN
#define REUNIX_V7FS_TOOL_BIN "./v7fs_tool"
#endif

#ifndef REUNIX_TEST_OUTPUT_DIR
#define REUNIX_TEST_OUTPUT_DIR "."
#endif

#define V7_BSIZE 512U

/* Build a minimal synthetic 64-block V7 filesystem image (raw, no MBR). */
static void create_synthetic_v7_image(const char *path)
{
    uint8_t disk[64 * V7_BSIZE];
    uint8_t *sb = disk + V7_BSIZE;
    uint8_t *root_ino_slot = disk + 2U * V7_BSIZE + 1U * 64U; /* ino 2 */
    uint8_t *root_dir_blk = disk + 4U * V7_BSIZE;
    uint16_t s_isize = 4U;
    int32_t s_fsize = 64;
    int16_t s_nfree = 10;
    int32_t s_free[50];
    int16_t s_ninode = 4;
    uint16_t s_inode[100];
    int32_t s_tfree = 10;
    uint16_t s_tinode = 4;
    FILE *file;

    memset(disk, 0, sizeof(disk));
    memset(s_free, 0, sizeof(s_free));
    memset(s_inode, 0, sizeof(s_inode));
    for (int i = 0; i < 10; i++) {
        s_free[i] = 5 + i;
    }
    for (int i = 0; i < 4; i++) {
        s_inode[i] = (uint16_t)(3 + i);
    }

    memcpy(sb + 0, &s_isize, 2U);
    memcpy(sb + 4, &s_fsize, 4U);
    memcpy(sb + 8, &s_nfree, 2U);
    memcpy(sb + 12, s_free, sizeof(s_free));
    memcpy(sb + 212, &s_ninode, 2U);
    memcpy(sb + 214, s_inode, sizeof(s_inode));
    memcpy(sb + 424, &s_tfree, 4U);
    memcpy(sb + 428, &s_tinode, 2U);

    /* Root inode (ino 2): IFDIR | 0755, size 32, addr[0] = block 4 */
    {
        uint16_t mode = 0040755U;
        int16_t nlink = 2;
        int32_t size = 32;
        memcpy(root_ino_slot + 0, &mode, 2U);
        memcpy(root_ino_slot + 2, &nlink, 2U);
        memcpy(root_ino_slot + 8, &size, 4U);
        root_ino_slot[12] = 4U;
    }

    /* Root directory entries: "." and ".." */
    {
        uint16_t ino2 = 2U;
        memcpy(root_dir_blk + 0, &ino2, 2U);
        root_dir_blk[2] = '.';
        memcpy(root_dir_blk + 16, &ino2, 2U);
        root_dir_blk[18] = '.';
        root_dir_blk[19] = '.';
    }

    file = fopen(path, "wb");
    UDE_CHECK(file != NULL);
    if (file != NULL) {
        fwrite(disk, 1U, sizeof(disk), file);
        fclose(file);
    }
}

int main(void)
{
    char img_path[1024];
    char payload_path[1024];
    char cat_path[1024];
    char command[3072];
    FILE *file;
    char read_back[64];

    snprintf(img_path, sizeof(img_path), "%s/synthetic_v7.img", REUNIX_TEST_OUTPUT_DIR);
    snprintf(payload_path, sizeof(payload_path), "%s/payload.txt", REUNIX_TEST_OUTPUT_DIR);
    snprintf(cat_path, sizeof(cat_path), "%s/cat_out.txt", REUNIX_TEST_OUTPUT_DIR);

    create_synthetic_v7_image(img_path);

    file = fopen(payload_path, "wb");
    UDE_CHECK(file != NULL);
    if (file != NULL) {
        fputs("Hello V7/x86!\n", file);
        fclose(file);
    }

    snprintf(command, sizeof(command), "\"%s\" put \"%s\" a \"%s\" /hello.txt 0644",
             REUNIX_V7FS_TOOL_BIN, img_path, payload_path);
    UDE_CHECK_EQUAL_INT(0, system(command));

    snprintf(command, sizeof(command), "\"%s\" mknod \"%s\" a /fb0 020666 8 0",
             REUNIX_V7FS_TOOL_BIN, img_path);
    UDE_CHECK_EQUAL_INT(0, system(command));

    snprintf(command, sizeof(command), "\"%s\" ls \"%s\" a / > /dev/null",
             REUNIX_V7FS_TOOL_BIN, img_path);
    UDE_CHECK_EQUAL_INT(0, system(command));

    snprintf(command, sizeof(command), "\"%s\" cat \"%s\" a /hello.txt > \"%s\"",
             REUNIX_V7FS_TOOL_BIN, img_path, cat_path);
    UDE_CHECK_EQUAL_INT(0, system(command));

    memset(read_back, 0, sizeof(read_back));
    file = fopen(cat_path, "rb");
    UDE_CHECK(file != NULL);
    if (file != NULL) {
        fread(read_back, 1U, sizeof(read_back) - 1U, file);
        fclose(file);
        UDE_CHECK_EQUAL_INT(0, strcmp(read_back, "Hello V7/x86!\n"));
    }

    return ude_test_finish("v7fs_tool");
}
