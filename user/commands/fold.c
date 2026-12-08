/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of fold(1). */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void fold_line(const char *line, int width, bool space_break)
{
    size_t len = strlen(line);
    size_t start = 0;

    while (start < len) {
        int col = 0;
        size_t pos = start;
        size_t last_space = (size_t)-1;
        while (pos < len) {
            int next_col = col;
            if (line[pos] == '\t') {
                next_col = (col + 8) & ~7;
            } else if (line[pos] == '\b') {
                next_col = col > 0 ? col - 1 : 0;
            } else {
                next_col = col + 1;
            }
            if (next_col > width && pos > start) {
                break;
            }
            if (line[pos] == ' ' || line[pos] == '\t') {
                last_space = pos;
            }
            col = next_col;
            pos++;
        }
        if (pos < len && space_break && last_space != (size_t)-1 && last_space >= start) {
            pos = last_space + 1U;
        }
        for (size_t k = start; k < pos; k++) {
            putchar(line[k]);
        }
        putchar('\n');
        start = pos;
    }
    if (len == 0) {
        putchar('\n');
    }
}

static void fold_stream(FILE *fp, int width, bool space_break)
{
    char line[4096];
    while (fgets(line, (int)sizeof(line), fp) != NULL) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1U] == '\n') {
            line[--len] = '\0';
        }
        fold_line(line, width, space_break);
    }
}

int main(int argc, char **argv)
{
    int width = 80;
    bool space_break = false;
    int argi = 1;
    int status = 0;

    while (argi < argc && argv[argi][0] == '-' && argv[argi][1] != '\0') {
        if (strcmp(argv[argi], "--") == 0) {
            argi++;
            break;
        }
        if (strcmp(argv[argi], "-s") == 0) {
            space_break = true;
            argi++;
        } else if (strcmp(argv[argi], "-w") == 0) {
            if (argi + 1 >= argc) {
                fprintf(stderr, "fold: missing width\n");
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
            fprintf(stderr, "fold: invalid option %s\n", argv[argi]);
            return 1;
        }
    }

    if (width <= 0) {
        fprintf(stderr, "fold: invalid width\n");
        return 1;
    }

    if (argi >= argc) {
        fold_stream(stdin, width, space_break);
        return 0;
    }

    for (int i = argi; i < argc; i++) {
        FILE *fp = (strcmp(argv[i], "-") == 0) ? stdin : fopen(argv[i], "r");
        if (fp == NULL) {
            fprintf(stderr, "fold: cannot open %s\n", argv[i]);
            status = 1;
            continue;
        }
        fold_stream(fp, width, space_break);
        if (fp != stdin) {
            fclose(fp);
        }
    }
    return status;
}
