/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of paste(1). */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define PASTE_MAX_FILES 16

static bool read_line_strip(FILE *fp, char *buf, size_t cap)
{
    size_t len;
    if (fgets(buf, (int)cap, fp) == NULL) {
        return false;
    }
    len = strlen(buf);
    if (len > 0 && buf[len - 1U] == '\n') {
        buf[len - 1U] = '\0';
    }
    return true;
}

int main(int argc, char **argv)
{
    const char *delims = "\t";
    size_t dlen;
    bool serial = false;
    int argi = 1;
    FILE *fps[PASTE_MAX_FILES];
    int nfiles = 0;
    char line[2048];

    while (argi < argc && argv[argi][0] == '-' && argv[argi][1] != '\0') {
        if (strcmp(argv[argi], "--") == 0) {
            argi++;
            break;
        }
        if (strcmp(argv[argi], "-s") == 0) {
            serial = true;
            argi++;
        } else if (strncmp(argv[argi], "-d", 2) == 0) {
            delims = argv[argi][2] != '\0' ? argv[argi] + 2
                                          : (argi + 1 < argc ? argv[++argi] : "\t");
            argi++;
        } else {
            fprintf(stderr, "paste: invalid option %s\n", argv[argi]);
            return 1;
        }
    }

    dlen = strlen(delims);
    if (dlen == 0) {
        delims = "\t";
        dlen = 1;
    }

    if (argi >= argc) {
        fps[nfiles++] = stdin;
    } else {
        for (int i = argi; i < argc && nfiles < PASTE_MAX_FILES; i++) {
            FILE *fp = (strcmp(argv[i], "-") == 0) ? stdin : fopen(argv[i], "r");
            if (fp == NULL) {
                fprintf(stderr, "paste: cannot open %s\n", argv[i]);
                for (int j = 0; j < nfiles; j++) {
                    if (fps[j] != stdin) {
                        fclose(fps[j]);
                    }
                }
                return 1;
            }
            fps[nfiles++] = fp;
        }
    }

    if (serial) {
        for (int i = 0; i < nfiles; i++) {
            bool first = true;
            size_t di = 0;
            while (read_line_strip(fps[i], line, sizeof(line))) {
                if (!first) {
                    putchar(delims[di % dlen]);
                    di++;
                }
                fputs(line, stdout);
                first = false;
            }
            if (!first) {
                putchar('\n');
            }
        }
    } else {
        for (;;) {
            bool any = false;
            static char row[PASTE_MAX_FILES][512];
            for (int i = 0; i < nfiles; i++) {
                if (read_line_strip(fps[i], row[i], sizeof(row[i]))) {
                    any = true;
                } else {
                    row[i][0] = '\0';
                }
            }
            if (!any) {
                break;
            }
            for (int i = 0; i < nfiles; i++) {
                if (i > 0) {
                    putchar(delims[(size_t)(i - 1) % dlen]);
                }
                fputs(row[i], stdout);
            }
            putchar('\n');
        }
    }

    for (int j = 0; j < nfiles; j++) {
        if (fps[j] != stdin) {
            fclose(fps[j]);
        }
    }
    return 0;
}
