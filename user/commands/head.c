/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of head(1). */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int head_stream(FILE *fp, long lines)
{
    long count = 0;
    int ch;

    if (lines <= 0) {
        return 0;
    }
    while ((ch = fgetc(fp)) != EOF) {
        putchar(ch);
        if (ch == '\n') {
            count++;
            if (count >= lines) {
                break;
            }
        }
    }
    return ferror(fp) ? 1 : 0;
}

int main(int argc, char **argv)
{
    long lines = 10;
    int argi = 1;
    int status = 0;
    int file_count;

    while (argi < argc && argv[argi][0] == '-' && argv[argi][1] != '\0') {
        if (strcmp(argv[argi], "--") == 0) {
            argi++;
            break;
        }
        if (strcmp(argv[argi], "-n") == 0) {
            if (argi + 1 >= argc) {
                fprintf(stderr, "head: option requires an argument -- n\n");
                return 1;
            }
            lines = (long)atoi(argv[++argi]);
            argi++;
        } else if (argv[argi][1] >= '0' && argv[argi][1] <= '9') {
            lines = (long)atoi(argv[argi] + 1);
            argi++;
        } else if (argv[argi][1] == 'n' && argv[argi][2] >= '0' && argv[argi][2] <= '9') {
            lines = (long)atoi(argv[argi] + 2);
            argi++;
        } else {
            fprintf(stderr, "head: invalid option %s\n", argv[argi]);
            return 1;
        }
    }

    if (lines < 0) {
        fprintf(stderr, "head: illegal line count\n");
        return 1;
    }

    file_count = argc - argi;
    if (file_count <= 0) {
        return head_stream(stdin, lines);
    }

    for (int i = argi; i < argc; i++) {
        FILE *fp = (strcmp(argv[i], "-") == 0) ? stdin : fopen(argv[i], "r");
        if (fp == NULL) {
            fprintf(stderr, "head: cannot open %s\n", argv[i]);
            status = 1;
            continue;
        }
        if (file_count > 1) {
            printf("%s==> %s <==\n", i > argi ? "\n" : "", argv[i]);
        }
        if (head_stream(fp, lines) != 0) {
            status = 1;
        }
        if (fp != stdin) {
            fclose(fp);
        }
    }
    return status;
}
