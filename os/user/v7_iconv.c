/* ReUnix project code; not part of original Research Unix V7. */
/* Minimal POSIX iconv implementation (UTF-8, ASCII/Latin-1, UTF-16LE/BE)
   for the IA-32 True Unix userland library. */

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <iconv.h>

enum {
    V7_ENC_UTF8 = 0,
    V7_ENC_LATIN1 = 1,
    V7_ENC_ASCII = 2,
    V7_ENC_UTF16LE = 3,
    V7_ENC_UTF16BE = 4
};

struct v7_iconv_cd {
    int from;
    int to;
};

static int v7_iconv_name(const char *name)
{
    char clean[32];
    size_t length = 0;

    if (name == NULL)
        return -1;
    for (const char *cursor = name; *cursor != '\0' && length + 1 < sizeof(clean); cursor++) {
        char ch = *cursor;
        if (ch == '-' || ch == '_' || ch == ' ')
            continue;
        if (ch >= 'A' && ch <= 'Z')
            ch = (char)(ch - 'A' + 'a');
        clean[length++] = ch;
    }
    clean[length] = '\0';

    if (strcmp(clean, "utf8") == 0)
        return V7_ENC_UTF8;
    if (strcmp(clean, "iso88591") == 0 || strcmp(clean, "latin1") == 0 || strcmp(clean, "iso8859-1") == 0)
        return V7_ENC_LATIN1;
    if (strcmp(clean, "ascii") == 0 || strcmp(clean, "usascii") == 0 ||
        strcmp(clean, "ansix3.41968") == 0 || strcmp(clean, "ansix3.4-1968") == 0)
        return V7_ENC_ASCII;
    if (strcmp(clean, "utf16le") == 0)
        return V7_ENC_UTF16LE;
    if (strcmp(clean, "utf16be") == 0)
        return V7_ENC_UTF16BE;
    return -1;
}

iconv_t iconv_open(const char *tocode, const char *fromcode)
{
    int to = v7_iconv_name(tocode);
    int from = v7_iconv_name(fromcode);
    struct v7_iconv_cd *cd;

    if (to < 0 || from < 0) {
        errno = EINVAL;
        return (iconv_t)-1;
    }
    cd = (struct v7_iconv_cd *)malloc(sizeof(*cd));
    if (cd == NULL) {
        errno = ENOMEM;
        return (iconv_t)-1;
    }
    cd->from = from;
    cd->to = to;
    return (iconv_t)cd;
}

static int v7_iconv_decode(int enc, const unsigned char *input, size_t available,
                           uint32_t *codepoint, size_t *consumed)
{
    switch (enc) {
    case V7_ENC_UTF8: {
        unsigned char first = input[0];
        if (first < 0x80) {
            *codepoint = first;
            *consumed = 1;
            return 0;
        }
        if ((first & 0xE0) == 0xC0) {
            if (available < 2)
                return -1;
            if ((input[1] & 0xC0) != 0x80)
                return -2;
            *codepoint = ((uint32_t)(first & 0x1F) << 6) | (uint32_t)(input[1] & 0x3F);
            *consumed = 2;
            return *codepoint < 0x80 ? -2 : 0;
        }
        if ((first & 0xF0) == 0xE0) {
            if (available < 3)
                return -1;
            if ((input[1] & 0xC0) != 0x80 || (input[2] & 0xC0) != 0x80)
                return -2;
            *codepoint = ((uint32_t)(first & 0x0F) << 12) | ((uint32_t)(input[1] & 0x3F) << 6) |
                         (uint32_t)(input[2] & 0x3F);
            *consumed = 3;
            return *codepoint < 0x800 ? -2 : 0;
        }
        if ((first & 0xF8) == 0xF0) {
            if (available < 4)
                return -1;
            if ((input[1] & 0xC0) != 0x80 || (input[2] & 0xC0) != 0x80 || (input[3] & 0xC0) != 0x80)
                return -2;
            *codepoint = ((uint32_t)(first & 0x07) << 18) | ((uint32_t)(input[1] & 0x3F) << 12) |
                         ((uint32_t)(input[2] & 0x3F) << 6) | (uint32_t)(input[3] & 0x3F);
            *consumed = 4;
            return (*codepoint < 0x10000 || *codepoint > 0x10FFFF) ? -2 : 0;
        }
        return -2;
    }
    case V7_ENC_LATIN1:
        *codepoint = input[0];
        *consumed = 1;
        return 0;
    case V7_ENC_ASCII:
        if (input[0] >= 0x80)
            return -2;
        *codepoint = input[0];
        *consumed = 1;
        return 0;
    case V7_ENC_UTF16LE:
    case V7_ENC_UTF16BE: {
        uint32_t unit;
        if (available < 2)
            return -1;
        unit = enc == V7_ENC_UTF16LE ? (uint32_t)input[0] | ((uint32_t)input[1] << 8)
                                     : ((uint32_t)input[0] << 8) | (uint32_t)input[1];
        if (unit >= 0xD800 && unit <= 0xDBFF) {
            uint32_t low;
            if (available < 4)
                return -1;
            low = enc == V7_ENC_UTF16LE ? (uint32_t)input[2] | ((uint32_t)input[3] << 8)
                                        : ((uint32_t)input[2] << 8) | (uint32_t)input[3];
            if (low < 0xDC00 || low > 0xDFFF)
                return -2;
            *codepoint = 0x10000 + (((unit - 0xD800) << 10) | (low - 0xDC00));
            *consumed = 4;
            return 0;
        }
        if (unit >= 0xDC00 && unit <= 0xDFFF)
            return -2;
        *codepoint = unit;
        *consumed = 2;
        return 0;
    }
    default:
        return -2;
    }
}

static int v7_iconv_encode(int enc, uint32_t codepoint, unsigned char *output, size_t available, size_t *written)
{
    switch (enc) {
    case V7_ENC_UTF8:
        if (codepoint < 0x80) {
            if (available < 1)
                return -1;
            output[0] = (unsigned char)codepoint;
            *written = 1;
            return 0;
        }
        if (codepoint < 0x800) {
            if (available < 2)
                return -1;
            output[0] = (unsigned char)(0xC0 | (codepoint >> 6));
            output[1] = (unsigned char)(0x80 | (codepoint & 0x3F));
            *written = 2;
            return 0;
        }
        if (codepoint < 0x10000) {
            if (available < 3)
                return -1;
            output[0] = (unsigned char)(0xE0 | (codepoint >> 12));
            output[1] = (unsigned char)(0x80 | ((codepoint >> 6) & 0x3F));
            output[2] = (unsigned char)(0x80 | (codepoint & 0x3F));
            *written = 3;
            return 0;
        }
        if (available < 4)
            return -1;
        output[0] = (unsigned char)(0xF0 | (codepoint >> 18));
        output[1] = (unsigned char)(0x80 | ((codepoint >> 12) & 0x3F));
        output[2] = (unsigned char)(0x80 | ((codepoint >> 6) & 0x3F));
        output[3] = (unsigned char)(0x80 | (codepoint & 0x3F));
        *written = 4;
        return 0;
    case V7_ENC_LATIN1:
    case V7_ENC_ASCII:
        if (codepoint > (enc == V7_ENC_ASCII ? 0x7F : 0xFF))
            return -2;
        if (available < 1)
            return -1;
        output[0] = (unsigned char)codepoint;
        *written = 1;
        return 0;
    case V7_ENC_UTF16LE:
    case V7_ENC_UTF16BE: {
        uint32_t high;
        uint32_t low;
        if (codepoint >= 0x10000) {
            uint32_t value = codepoint - 0x10000;
            high = 0xD800 + (value >> 10);
            low = 0xDC00 + (value & 0x3FF);
            if (available < 4)
                return -1;
            if (enc == V7_ENC_UTF16LE) {
                output[0] = (unsigned char)(high & 0xFF);
                output[1] = (unsigned char)(high >> 8);
                output[2] = (unsigned char)(low & 0xFF);
                output[3] = (unsigned char)(low >> 8);
            } else {
                output[0] = (unsigned char)(high >> 8);
                output[1] = (unsigned char)(high & 0xFF);
                output[2] = (unsigned char)(low >> 8);
                output[3] = (unsigned char)(low & 0xFF);
            }
            *written = 4;
            return 0;
        }
        if (available < 2)
            return -1;
        if (enc == V7_ENC_UTF16LE) {
            output[0] = (unsigned char)(codepoint & 0xFF);
            output[1] = (unsigned char)(codepoint >> 8);
        } else {
            output[0] = (unsigned char)(codepoint >> 8);
            output[1] = (unsigned char)(codepoint & 0xFF);
        }
        *written = 2;
        return 0;
    }
    default:
        return -2;
    }
}

size_t iconv(iconv_t cd_handle, char **input, size_t *input_left, char **output, size_t *output_left)
{
    struct v7_iconv_cd *cd = (struct v7_iconv_cd *)cd_handle;

    if (cd == NULL) {
        errno = EBADF;
        return (size_t)-1;
    }
    if (input == NULL || *input == NULL) {
        return 0;
    }
    while (*input_left > 0) {
        uint32_t codepoint = 0;
        size_t consumed = 0;
        size_t written = 0;
        int status = v7_iconv_decode(cd->from, (const unsigned char *)*input, *input_left, &codepoint, &consumed);
        if (status == -1) {
            errno = EINVAL;
            return (size_t)-1;
        }
        if (status == -2) {
            errno = EILSEQ;
            return (size_t)-1;
        }
        status = v7_iconv_encode(cd->to, codepoint, (unsigned char *)*output,
                                 output_left != NULL ? *output_left : 0, &written);
        if (status == -1) {
            errno = E2BIG;
            return (size_t)-1;
        }
        if (status == -2) {
            errno = EILSEQ;
            return (size_t)-1;
        }
        *input += consumed;
        *input_left -= consumed;
        if (output != NULL)
            *output += written;
        if (output_left != NULL)
            *output_left -= written;
    }
    return 0;
}

int iconv_close(iconv_t cd_handle)
{
    struct v7_iconv_cd *cd = (struct v7_iconv_cd *)cd_handle;
    if (cd == NULL) {
        errno = EBADF;
        return -1;
    }
    free(cd);
    return 0;
}
