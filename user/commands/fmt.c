/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of fmt(1). */

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void fmt_stream(FILE *fp, int width)
{
    char line[4096];
    int col = 0;

    while (fgets(line, (int)sizeof(line), fp) != NULL) {
        const char *p = line;
        bool blank = true;
        while (*p != '\0') {
            if (!isspace((unsigned char)*p)) {
                blank = false;
                break;
            }
            p++;
        }
        if (blank) {
            if (col > 0) {
                putchar('\n');
                col = 0;
            }
            putchar('\n');
            continue;
        }
        p = line;
        while (*p != '\0') {
            char word[512];
            int wlen = 0;
            while (*p != '\0' && isspace((unsigned char)*p)) {
                p++;
            }
            if (*p == '\0') {
                break;
            }
            while (*p != '\0' && !isspace((unsigned char)*p) && wlen + 1 < (int)sizeof(word)) {
                word[wlen++] = *p++;
            }
            word[wlen] = '\0';
            if (col == 0) {
                fputs(word, stdout);
                col = wlen;
            } else if (col + 1 + wlen <= width) {
                putchar(' ');
                fputs(word, stdout);
                col += 1 + wlen;
            } else {
                putchar('\n');
                fputs(word, stdout);
                col = wlen;
            }
        }
    }
    if (col > 0) {
        putchar('\n');
    }
}

int main(int argc, char **argv)
{
    int width = 72;
    int argi = 1;
    int status = 0;

    while (argi < argc && argv[argi][0] == '-' && argv[argi][1] != '\0') {
        if (strcmp(argv[argi], "--") == 0) {
            argi++;
            break;
        }
        if (strcmp(argv[argi], "-w") == 0) {
            if (argi + 1 >= argc) {
                fprintf(stderr, "fmt: missing width\n");
                return 1;
            }
            width = atoi(argv[++argi]);
            argi++;
        } else if (argv[argi][1] == 'w' && argv[argi][2] != '\0') {
            width = atoi(argv[argi] + 2);
            argi++;
        } else if (argv[argi][1] >= '0' && argv[argi][1] <= '9') {
            width = atoi(argv[argi] + 1);
            argi++;
        } else {
            fprintf(stderr, "fmt: invalid option %s\n", argv[argi]);
            return 1;
        }
    }

    if (width <= 0) {
        fprintf(stderr, "fmt: invalid width\n");
        return 1;
    }

    if (argi >= argc) {
        fmt_stream(stdin, width);
        return 0;
    }

    for (int i = argi; i < argc; i++) {
        FILE *fp = (strcmp(argv[i], "-") == 0) ? stdin : fopen(argv[i], "r");
        if (fp == NULL) {
            fprintf(stderr, "fmt: cannot open %s\n", argv[i]);
            status = 1;
            continue;
        }
        fmt_stream(fp, width);
        if (fp != stdin) {
            fclose(fp);
        }
    }
    return status;
}
