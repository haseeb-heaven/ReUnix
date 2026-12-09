/* ReUnix project code; not part of original Research Unix V7.
 *
 * Pure-C11 POSIX/V7 tar archive parser and builder.  Operates strictly on
 * caller-supplied memory buffers so it runs both in-process under V7 and in
 * host CTest unit tests without exec'ing an external binary.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "mw/mw_tar.h"

static bool is_zero_block(const unsigned char *blk)
{
    size_t i;

    for (i = 0; i < MW_TAR_BLOCK_SIZE; i++) {
        if (blk[i] != 0)
            return false;
    }
    return true;
}

static uint32_t parse_octal(const unsigned char *field, size_t len)
{
    uint32_t value = 0;
    size_t i = 0;

    while (i < len && (field[i] == ' ' || field[i] == '\0'))
        i++;
    while (i < len && field[i] >= '0' && field[i] <= '7') {
        value = (value << 3) + (uint32_t)(field[i] - '0');
        i++;
    }
    return value;
}

static uint32_t header_checksum(const unsigned char *hdr)
{
    uint32_t sum = 0;
    size_t i;

    for (i = 0; i < MW_TAR_BLOCK_SIZE; i++) {
        if (i >= 148U && i < 156U)
            sum += (uint32_t)' ';
        else
            sum += (uint32_t)hdr[i];
    }
    return sum;
}

static void write_octal(unsigned char *field, size_t len, uint32_t value)
{
    size_t i;

    if (len == 0)
        return;
    memset(field, '0', len - 1);
    field[len - 1] = '\0';
    for (i = len - 1; i > 0; i--) {
        field[i - 1] = (unsigned char)('0' + (value & 7U));
        value >>= 3;
    }
}

int mw_tar_parse(const unsigned char *buf, size_t buf_len,
                 mw_tar_entry *entries, int max_entries)
{
    size_t offset = 0;
    int count = 0;

    if (buf == NULL || entries == NULL || max_entries <= 0)
        return -1;

    while (offset + MW_TAR_BLOCK_SIZE <= buf_len) {
        const unsigned char *hdr = buf + offset;
        uint32_t expected_sum;
        uint32_t actual_sum;
        uint32_t size;
        char typeflag;
        size_t padded;

        if (is_zero_block(hdr))
            break;

        expected_sum = parse_octal(hdr + 148U, 8U);
        actual_sum = header_checksum(hdr);
        if (expected_sum != actual_sum)
            return -1;

        size = parse_octal(hdr + 124U, 12U);
        typeflag = (char)hdr[156U];
        offset += MW_TAR_BLOCK_SIZE;

        if (offset + (size_t)size > buf_len)
            return -1;

        if (count < max_entries) {
            size_t nlen = 0;

            while (nlen < MW_TAR_NAME_MAX - 1 && hdr[nlen] != '\0') {
                entries[count].name[nlen] = (char)hdr[nlen];
                nlen++;
            }
            entries[count].name[nlen] = '\0';
            entries[count].mode = parse_octal(hdr + 100U, 8U);
            entries[count].size = size;
            entries[count].is_dir = (typeflag == '5') ||
                                    (nlen > 0 && entries[count].name[nlen - 1] == '/');
            entries[count].data_offset = offset;
            count++;
        }

        padded = ((size_t)size + MW_TAR_BLOCK_SIZE - 1U) & ~(MW_TAR_BLOCK_SIZE - 1U);
        if (offset + padded > buf_len)
            return -1;
        offset += padded;
    }
    return count;
}

int mw_tar_append(unsigned char *buf, size_t capacity, size_t used,
                  const char *name, uint32_t mode, bool is_dir,
                  const unsigned char *data, size_t data_len)
{
    unsigned char *hdr;
    size_t padded_data;
    size_t name_len;
    uint32_t sum;

    if (buf == NULL || name == NULL || name[0] == '\0')
        return -1;
    if (is_dir)
        data_len = 0;
    padded_data = (data_len + MW_TAR_BLOCK_SIZE - 1U) & ~(MW_TAR_BLOCK_SIZE - 1U);
    if (used + MW_TAR_BLOCK_SIZE + padded_data > capacity)
        return -1;

    hdr = buf + used;
    memset(hdr, 0, MW_TAR_BLOCK_SIZE);

    name_len = strlen(name);
    if (name_len >= MW_TAR_NAME_MAX)
        name_len = MW_TAR_NAME_MAX - 1;
    memcpy(hdr, name, name_len);

    write_octal(hdr + 100U, 8U, mode & 07777U);
    write_octal(hdr + 108U, 8U, 0U);
    write_octal(hdr + 116U, 8U, 0U);
    write_octal(hdr + 124U, 12U, (uint32_t)data_len);
    write_octal(hdr + 136U, 12U, 0U);
    memset(hdr + 148U, ' ', 8U);
    hdr[156U] = (unsigned char)(is_dir ? '5' : '0');
    memcpy(hdr + 257U, "ustar", 5U);
    hdr[262U] = ' ';
    hdr[263U] = '0';
    hdr[264U] = '0';

    sum = header_checksum(hdr);
    write_octal(hdr + 148U, 7U, sum);
    hdr[155U] = ' ';

    if (data_len > 0 && data != NULL) {
        memset(buf + used + MW_TAR_BLOCK_SIZE, 0, padded_data);
        memcpy(buf + used + MW_TAR_BLOCK_SIZE, data, data_len);
    }
    return (int)(used + MW_TAR_BLOCK_SIZE + padded_data);
}

int mw_tar_finish(unsigned char *buf, size_t capacity, size_t used)
{
    size_t trailer = MW_TAR_BLOCK_SIZE * 2U;

    if (buf == NULL || used + trailer > capacity)
        return -1;
    memset(buf + used, 0, trailer);
    return (int)(used + trailer);
}
