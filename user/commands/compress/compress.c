/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of LZW compress(1) (.Z 12-bit format). */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LZW_MAX_BITS 12
#define LZW_TABLE_SIZE 4096
#define LZW_CLEAR 256
#define LZW_FIRST 257

typedef struct lzw_bit_writer {
    FILE *out;
    uint32_t acc;
    int bits;
} lzw_bit_writer;

static void bw_write(lzw_bit_writer *bw, uint16_t code, int nbits)
{
    bw->acc |= ((uint32_t)code) << bw->bits;
    bw->bits += nbits;
    while (bw->bits >= 8) {
        fputc((int)(bw->acc & 0xffU), bw->out);
        bw->acc >>= 8;
        bw->bits -= 8;
    }
}

static void bw_flush(lzw_bit_writer *bw)
{
    if (bw->bits > 0) {
        fputc((int)(bw->acc & 0xffU), bw->out);
        bw->acc = 0;
        bw->bits = 0;
    }
}

typedef struct lzw_bit_reader {
    FILE *in;
    uint32_t acc;
    int bits;
} lzw_bit_reader;

static int br_read(lzw_bit_reader *br, int nbits)
{
    uint16_t code;
    while (br->bits < nbits) {
        int c = fgetc(br->in);
        if (c == EOF) {
            return -1;
        }
        br->acc |= ((uint32_t)(uint8_t)c) << br->bits;
        br->bits += 8;
    }
    code = (uint16_t)(br->acc & ((1U << nbits) - 1U));
    br->acc >>= nbits;
    br->bits -= nbits;
    return (int)code;
}

static int compress_stream(FILE *in, FILE *out)
{
    static int16_t prefix[LZW_TABLE_SIZE];
    static uint8_t suffix[LZW_TABLE_SIZE];
    lzw_bit_writer bw = {out, 0U, 0};
    int next_code = LZW_FIRST;
    int nbits = 9;
    int cur;
    int ch;

    fputc(0x1f, out);
    fputc(0x9d, out);
    fputc(0x80 | LZW_MAX_BITS, out);

    cur = fgetc(in);
    if (cur == EOF) {
        return 0;
    }

    while ((ch = fgetc(in)) != EOF) {
        int found = -1;
        for (int i = LZW_FIRST; i < next_code; i++) {
            if (prefix[i] == cur && suffix[i] == (uint8_t)ch) {
                found = i;
                break;
            }
        }
        if (found >= 0) {
            cur = found;
        } else {
            bw_write(&bw, (uint16_t)cur, nbits);
            if (next_code < LZW_TABLE_SIZE) {
                if (next_code == (1 << nbits) && nbits < LZW_MAX_BITS) {
                    nbits++;
                }
                prefix[next_code] = (int16_t)cur;
                suffix[next_code] = (uint8_t)ch;
                next_code++;
            } else {
                bw_write(&bw, LZW_CLEAR, nbits);
                next_code = LZW_FIRST;
                nbits = 9;
            }
            cur = ch;
        }
    }
    bw_write(&bw, (uint16_t)cur, nbits);
    bw_flush(&bw);
    return ferror(out) ? 1 : 0;
}

static int decompress_stream(FILE *in, FILE *out)
{
    static int16_t prefix[LZW_TABLE_SIZE];
    static uint8_t suffix[LZW_TABLE_SIZE];
    static uint8_t stack[LZW_TABLE_SIZE];
    int m1 = fgetc(in);
    int m2 = fgetc(in);
    int flags = fgetc(in);
    lzw_bit_reader br = {in, 0U, 0};
    int nbits = 9;
    int next_code = LZW_FIRST;
    int old_code;
    int fin_char;
    int code;

    if (m1 != 0x1f || m2 != 0x9d || flags == EOF) {
        fprintf(stderr, "compress: not in .Z format\n");
        return 1;
    }
    old_code = br_read(&br, nbits);
    if (old_code < 0) {
        return 0;
    }
    fin_char = old_code;
    fputc(fin_char, out);

    while ((code = br_read(&br, nbits)) >= 0) {
        int in_code = code;
        int sp = 0;
        if (code == LZW_CLEAR) {
            next_code = LZW_FIRST;
            nbits = 9;
            old_code = br_read(&br, nbits);
            if (old_code < 0) {
                break;
            }
            fin_char = old_code;
            fputc(fin_char, out);
            continue;
        }
        if (code >= next_code) {
            if (code > next_code) {
                fprintf(stderr, "compress: corrupt stream\n");
                return 1;
            }
            stack[sp++] = (uint8_t)fin_char;
            code = old_code;
        }
        while (code >= 256) {
            if (sp >= LZW_TABLE_SIZE) {
                fprintf(stderr, "compress: stack overflow\n");
                return 1;
            }
            stack[sp++] = suffix[code];
            code = prefix[code];
        }
        fin_char = code;
        stack[sp++] = (uint8_t)fin_char;
        while (sp > 0) {
            fputc(stack[--sp], out);
        }
        if (next_code < LZW_TABLE_SIZE) {
            prefix[next_code] = (int16_t)old_code;
            suffix[next_code] = (uint8_t)fin_char;
            next_code++;
            if (next_code == (1 << nbits) && nbits < LZW_MAX_BITS) {
                nbits++;
            }
        }
        old_code = in_code;
    }
    return ferror(out) ? 1 : 0;
}

int main(int argc, char **argv)
{
    bool decompress = false;
    bool to_stdout = false;
    int argi = 1;
    FILE *in = stdin;
    FILE *out = stdout;
    int rc;
    const char *prog = argv[0] != NULL ? argv[0] : "compress";
    const char *base = strrchr(prog, '/');

    base = base != NULL ? base + 1 : prog;
    if (strcmp(base, "uncompress") == 0 || strcmp(base, "zcat") == 0) {
        decompress = true;
    }
    if (strcmp(base, "zcat") == 0) {
        to_stdout = true;
    }

    while (argi < argc && argv[argi][0] == '-' && argv[argi][1] != '\0') {
        for (int j = 1; argv[argi][j] != '\0'; j++) {
            char f = argv[argi][j];
            if (f == 'd') {
                decompress = true;
            } else if (f == 'c') {
                to_stdout = true;
            } else if (f != 'f') {
                fprintf(stderr, "compress: invalid option -%c\n", f);
                return 1;
            }
        }
        argi++;
    }
    (void)to_stdout;

    if (argi < argc && strcmp(argv[argi], "-") != 0) {
        in = fopen(argv[argi], "rb");
        if (in == NULL) {
            fprintf(stderr, "compress: cannot open %s\n", argv[argi]);
            return 1;
        }
    }

    rc = decompress ? decompress_stream(in, out) : compress_stream(in, out);
    if (in != stdin) {
        fclose(in);
    }
    return rc;
}
