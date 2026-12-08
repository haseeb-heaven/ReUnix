/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of cut(1). */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CUT_MAX_POS 1024

static bool parse_list(const char *spec, bool selected[CUT_MAX_POS])
{
    const char *p = spec;

    memset(selected, 0, CUT_MAX_POS * sizeof(bool));
    while (*p != '\0') {
        int start = 0;
        int end = 0;
        if (*p == '-') {
            start = 1;
            p++;
            while (*p >= '0' && *p <= '9') {
                end = end * 10 + (*p - '0');
                p++;
            }
            if (end <= 0) {
                return false;
            }
        } else if (*p >= '0' && *p <= '9') {
            while (*p >= '0' && *p <= '9') {
                start = start * 10 + (*p - '0');
                p++;
            }
            if (start <= 0) {
                return false;
            }
            if (*p == '-') {
                p++;
                if (*p == '\0' || *p == ',') {
                    end = CUT_MAX_POS - 1;
                } else {
                    while (*p >= '0' && *p <= '9') {
                        end = end * 10 + (*p - '0');
                        p++;
                    }
                }
            } else {
                end = start;
            }
        } else {
            return false;
        }
        if (end >= CUT_MAX_POS) {
            end = CUT_MAX_POS - 1;
        }
        for (int idx = start; idx <= end; idx++) {
            selected[idx] = true;
        }
        if (*p == ',') {
            p++;
        } else if (*p != '\0') {
            return false;
        }
    }
    return true;
}

static void cut_stream(FILE *fp, bool by_char, bool suppress, char delim,
                       const bool selected[CUT_MAX_POS])
{
    char line[4096];

    while (fgets(line, (int)sizeof(line), fp) != NULL) {
        size_t len = strlen(line);
        bool has_nl = (len > 0 && line[len - 1U] == '\n');
        if (has_nl) {
            line[--len] = '\0';
        }
        if (by_char) {
            for (size_t i = 0; i < len; i++) {
                if (i + 1U < CUT_MAX_POS && selected[i + 1U]) {
                    putchar(line[i]);
                }
            }
            putchar('\n');
        } else {
            if (strchr(line, delim) == NULL) {
                if (!suppress) {
                    puts(line);
                }
                continue;
            }
            {
                int field = 1;
                bool first_out = true;
                size_t start = 0;
                for (size_t i = 0; i <= len; i++) {
                    if (i == len || line[i] == delim) {
                        if (field < CUT_MAX_POS && selected[field]) {
                            if (!first_out) {
                                putchar(delim);
                            }
                            for (size_t k = start; k < i; k++) {
                                putchar(line[k]);
                            }
                            first_out = false;
                        }
                        field++;
                        start = i + 1U;
                    }
                }
                putchar('\n');
            }
        }
    }
}

int main(int argc, char **argv)
{
    bool by_char = false;
    bool by_field = false;
    bool suppress = false;
    char delim = '\t';
    const char *list_spec = NULL;
    bool selected[CUT_MAX_POS];
    int argi = 1;
    int status = 0;

    while (argi < argc && argv[argi][0] == '-' && argv[argi][1] != '\0') {
        const char *arg = argv[argi];
        if (strcmp(arg, "--") == 0) {
            argi++;
            break;
        }
        if (strncmp(arg, "-c", 2) == 0) {
            by_char = true;
            list_spec = arg[2] != '\0' ? arg + 2 : (argi + 1 < argc ? argv[++argi] : NULL);
        } else if (strncmp(arg, "-f", 2) == 0) {
            by_field = true;
            list_spec = arg[2] != '\0' ? arg + 2 : (argi + 1 < argc ? argv[++argi] : NULL);
        } else if (strncmp(arg, "-d", 2) == 0) {
            const char *d = arg[2] != '\0' ? arg + 2 : (argi + 1 < argc ? argv[++argi] : NULL);
            if (d == NULL) {
                fprintf(stderr, "cut: missing delimiter\n");
                return 1;
            }
            delim = d[0];
        } else if (strcmp(arg, "-s") == 0) {
            suppress = true;
        } else {
            fprintf(stderr, "cut: invalid option %s\n", arg);
            return 1;
        }
        argi++;
    }

    if ((by_char == by_field) || list_spec == NULL || !parse_list(list_spec, selected)) {
        fprintf(stderr, "usage: cut -c|-f list [-d delim] [-s] [file ...]\n");
        return 1;
    }

    if (argi >= argc) {
        cut_stream(stdin, by_char, suppress, delim, selected);
        return 0;
    }

    for (int i = argi; i < argc; i++) {
        FILE *fp = (strcmp(argv[i], "-") == 0) ? stdin : fopen(argv[i], "r");
        if (fp == NULL) {
            fprintf(stderr, "cut: cannot open %s\n", argv[i]);
            status = 1;
            continue;
        }
        cut_stream(fp, by_char, suppress, delim, selected);
        if (fp != stdin) {
            fclose(fp);
        }
    }
    return status;
}
