/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of expand(1), V10-compatible tab stops. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_STOPS 100

static int stops[MAX_STOPS];
static int nstops;

static int parse_stops(const char *spec)
{
    nstops = 0;
    while (*spec != '\0') {
        int value = 0;
        while (*spec >= '0' && *spec <= '9') {
            value = value * 10 + (*spec++ - '0');
        }
        if (value <= 0 || value > 256 || nstops >= MAX_STOPS) {
            return -1;
        }
        if (nstops > 0 && value <= stops[nstops - 1]) {
            return -1;
        }
        stops[nstops++] = value;
        if (*spec == ',') {
            spec++;
        } else if (*spec != '\0') {
            return -1;
        }
    }
    return nstops > 0 ? 0 : -1;
}

static int next_stop(int column)
{
    int i;

    if (nstops == 0) {
        return (column | 7) + 1;
    }
    for (i = 0; i < nstops; i++) {
        if (stops[i] > column) {
            return stops[i];
        }
    }
    return column + 1;
}

static int expand_stream(FILE *fp)
{
    int c;
    int column = 0;

    while ((c = fgetc(fp)) != EOF) {
        if (c == '\t') {
            int target = next_stop(column);
            while (column < target) {
                putchar(' ');
                column++;
            }
        } else if (c == '\b') {
            if (column > 0) {
                column--;
            }
            putchar('\b');
        } else {
            putchar(c);
            if (c == '\n') {
                column = 0;
            } else {
                column++;
            }
        }
    }
    return ferror(fp) ? 1 : 0;
}

int main(int argc, char **argv)
{
    int argi = 1;
    int status = 0;
    int file_count;

    while (argi < argc && argv[argi][0] == '-' && argv[argi][1] != '\0') {
        if (strcmp(argv[argi], "--") == 0) {
            argi++;
            break;
        }
        if (strcmp(argv[argi], "-t") == 0) {
            if (argi + 1 >= argc || parse_stops(argv[argi + 1]) != 0) {
                fprintf(stderr, "expand: bad tab stop spec\n");
                return 1;
            }
            argi += 2;
        } else if (argv[argi][1] == 't') {
            if (parse_stops(argv[argi] + 2) != 0) {
                fprintf(stderr, "expand: bad tab stop spec\n");
                return 1;
            }
            argi++;
        } else if (argv[argi][1] >= '0' && argv[argi][1] <= '9') {
            if (parse_stops(argv[argi] + 1) != 0) {
                fprintf(stderr, "expand: bad tab stop spec\n");
                return 1;
            }
            argi++;
        } else {
            fprintf(stderr, "expand: invalid option %s\n", argv[argi]);
            return 1;
        }
    }

    file_count = argc - argi;
    if (file_count <= 0) {
        return expand_stream(stdin);
    }
    for (int i = argi; i < argc; i++) {
        FILE *fp = (strcmp(argv[i], "-") == 0) ? stdin : fopen(argv[i], "r");
        if (fp == NULL) {
            fprintf(stderr, "expand: cannot open %s\n", argv[i]);
            status = 1;
            continue;
        }
        if (expand_stream(fp) != 0) {
            status = 1;
        }
        if (fp != stdin) {
            fclose(fp);
        }
    }
    return status;
}
