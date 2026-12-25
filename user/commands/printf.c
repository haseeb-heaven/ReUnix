/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of printf(1), V10-compatible escapes. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FORMAT_CAPACITY 1024
#define SPEC_CAPACITY 24

static size_t unescape(const char *src, char *dst, size_t capacity)
{
    size_t out = 0;

    while (*src != '\0' && out + 1 < capacity) {
        if (*src != '\\') {
            dst[out++] = *src++;
            continue;
        }
        src++;
        switch (*src) {
        case 'n': dst[out++] = '\n'; src++; break;
        case 't': dst[out++] = '\t'; src++; break;
        case 'r': dst[out++] = '\r'; src++; break;
        case 'b': dst[out++] = '\b'; src++; break;
        case 'f': dst[out++] = '\f'; src++; break;
        case 'v': dst[out++] = '\v'; src++; break;
        case 'a': dst[out++] = '\a'; src++; break;
        case '\\': dst[out++] = '\\'; src++; break;
        case '0': {
            int value = 0;
            int digits = 0;
            src++;
            while (digits < 3 && *src >= '0' && *src <= '7') {
                value = value * 8 + (*src++ - '0');
                digits++;
            }
            dst[out++] = (char)value;
            break;
        }
        case '\0':
            dst[out++] = '\\';
            break;
        default:
            dst[out++] = *src++;
            break;
        }
    }
    dst[out] = '\0';
    return out;
}

static const char *next_arg(int argc, char **argv, int *argi)
{
    if (*argi < argc) {
        return argv[(*argi)++];
    }
    return NULL;
}

int main(int argc, char **argv)
{
    char format[FORMAT_CAPACITY];
    size_t format_len;

    if (argc < 2) {
        return 1;
    }
    format_len = unescape(argv[1], format, sizeof(format));

    for (int argi = 2; format_len > 0;) {
        const char *end = format + format_len;
        const char *cursor = format;
        int used_arg = 0;

        while (cursor < end) {
            if (*cursor != '%') {
                putchar((unsigned char)*cursor++);
                continue;
            }
            if (cursor + 1 < end && cursor[1] == '%') {
                putchar('%');
                cursor += 2;
                continue;
            }
            {
                char spec[SPEC_CAPACITY];
                size_t n = 0;
                char conv;
                const char *value;

                spec[n++] = '%';
                cursor++;
                while (cursor < end && *cursor != '\0' &&
                       strchr("-+ #0123456789.*", *cursor) != NULL &&
                       n + 2 < sizeof(spec)) {
                    if (*cursor == '*') {
                        const char *width = next_arg(argc, argv, &argi);
                        char digits[12];
                        snprintf(digits, sizeof(digits), "%d", width != NULL ? atoi(width) : 0);
                        for (int d = 0; digits[d] != '\0' && n + 2 < sizeof(spec); d++) {
                            spec[n++] = digits[d];
                        }
                        cursor++;
                    } else {
                        spec[n++] = *cursor++;
                    }
                }
                if (cursor < end && (*cursor == 'l' || *cursor == 'h')) {
                    cursor++;
                }
                if (cursor >= end) {
                    break;
                }
                conv = *cursor++;
                spec[n++] = conv;
                spec[n] = '\0';
                value = next_arg(argc, argv, &argi);
                if (value != NULL) {
                    used_arg = 1;
                }
                switch (conv) {
                case 's':
                    printf(spec, value != NULL ? value : "");
                    break;
                case 'c':
                    printf(spec, value != NULL ? (int)value[0] : 0);
                    break;
                case 'd':
                case 'i':
                case 'u':
                case 'o':
                case 'x':
                case 'X':
                    printf(spec, value != NULL ? atoi(value) : 0);
                    break;
                default:
                    printf("%%%c", conv);
                    break;
                }
            }
        }
        if (!used_arg || argi >= argc) {
            break;
        }
    }
    return 0;
}
