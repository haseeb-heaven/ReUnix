/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of tput(1) using ReUnix libtermlib. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "termlib.h"

static int out_char(int ch)
{
    return putchar(ch);
}

static const char *capability_id(const char *name)
{
    if (strcmp(name, "clear") == 0) return "cl";
    if (strcmp(name, "cup") == 0) return "cm";
    if (strcmp(name, "cols") == 0) return "co";
    if (strcmp(name, "lines") == 0) return "li";
    if (strcmp(name, "bold") == 0) return "md";
    if (strcmp(name, "sgr0") == 0) return "me";
    return name;
}

int main(int argc, char **argv)
{
    const char *term = getenv("TERM");
    const char *id;
    char entry[1024];
    char *area = NULL;
    char *cap;
    int argi = 1;
    int number;

    while (argi < argc && argv[argi][0] == '-') {
        if (strcmp(argv[argi], "-T") == 0 && argi + 1 < argc) {
            term = argv[++argi];
            argi++;
        } else if (strcmp(argv[argi], "--") == 0) {
            argi++;
            break;
        } else {
            fprintf(stderr, "tput: unknown option %s\n", argv[argi]);
            return 1;
        }
    }
    if (argi >= argc) {
        fprintf(stderr, "usage: tput [-T term] capability [args...]\n");
        return 1;
    }
    id = capability_id(argv[argi++]);
    if (strlen(id) != 2) {
        fprintf(stderr, "tput: unknown capability %s\n", id);
        return 1;
    }
    if (term == NULL || term[0] == '\0') {
        term = "dumb";
    }
    if (tgetent(entry, term) <= 0) {
        fprintf(stderr, "tput: unknown terminal %s\n", term);
        return 1;
    }

    number = tgetnum(id);
    if (number >= 0) {
        printf("%d\n", number);
        return 0;
    }
    if (tgetflag(id)) {
        return 0;
    }
    cap = tgetstr(id, &area);
    if (cap == NULL) {
        fprintf(stderr, "tput: no capability %s\n", id);
        return 1;
    }
    if (strcmp(id, "cm") == 0) {
        int row = argi < argc ? atoi(argv[argi++]) : 0;
        int col = argi < argc ? atoi(argv[argi++]) : 0;
        cap = tgoto(cap, col, row);
    }
    tputs(cap, 1, out_char);
    return 0;
}
