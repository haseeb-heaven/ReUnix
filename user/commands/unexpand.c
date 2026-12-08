/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of unexpand(1), V10-compatible -a option. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE_CAPACITY 512

static int expand_all;

static void emit_spaces(int count, int *column)
{
    while (count > 0) {
        int next = (*column + 8) & ~7;
        if (next - *column <= count) {
            putchar('\t');
            count -= next - *column;
            *column = next;
        } else {
            putchar(' ');
            (*column)++;
            count--;
        }
    }
}

static int column;
static int optimizing = 1;

static void unexpand_line(const char *line)
{
    int i = 0;

    while (line[i] != '\0') {
        if (line[i] == '\n') {
            putchar('\n');
            column = 0;
            optimizing = 1;
            i++;
            continue;
        }
        if (line[i] == ' ' && optimizing) {
            int count = 0;
            while (line[i] == ' ') {
                i++;
                count++;
            }
            emit_spaces(count, &column);
            continue;
        }
        if (line[i] == '\t' && optimizing) {
            putchar('\t');
            column = (column + 8) & ~7;
            i++;
            continue;
        }
        putchar(line[i]);
        column++;
        if (!expand_all && line[i] != ' ' && line[i] != '\t') {
            optimizing = 0;
        }
        i++;
    }
}

static int unexpand_stream(FILE *fp)
{
    char line[LINE_CAPACITY];

    column = 0;
    optimizing = 1;

    while (fgets(line, (int)sizeof(line), fp) != NULL) {
        unexpand_line(line);
    }
    return ferror(fp) ? 1 : 0;
}

int main(int argc, char **argv)
{
    int argi = 1;
    int status = 0;
    int file_count;

    while (argi < argc && argv[argi][0] == '-' && argv[argi][1] != '\0') {
        if (strcmp(argv[argi], "-a") == 0) {
            expand_all = 1;
            argi++;
        } else if (strcmp(argv[argi], "--") == 0) {
            argi++;
            break;
        } else {
            fprintf(stderr, "usage: unexpand [ -a ] file ...\n");
            return 1;
        }
    }

    file_count = argc - argi;
    if (file_count <= 0) {
        return unexpand_stream(stdin);
    }
    for (int i = argi; i < argc; i++) {
        FILE *fp = (strcmp(argv[i], "-") == 0) ? stdin : fopen(argv[i], "r");
        if (fp == NULL) {
            fprintf(stderr, "unexpand: cannot open %s\n", argv[i]);
            status = 1;
            continue;
        }
        if (unexpand_stream(fp) != 0) {
            status = 1;
        }
        if (fp != stdin) {
            fclose(fp);
        }
    }
    return status;
}
