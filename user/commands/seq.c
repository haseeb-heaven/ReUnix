/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of seq(1). */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool parse_long_val(const char *s, long *out)
{
    long sign = 1;
    long val = 0;

    if (s == NULL || *s == '\0') {
        return false;
    }
    if (*s == '-') {
        sign = -1;
        s++;
    } else if (*s == '+') {
        s++;
    }
    if (*s < '0' || *s > '9') {
        return false;
    }
    while (*s >= '0' && *s <= '9') {
        val = val * 10 + (*s - '0');
        s++;
    }
    if (*s != '\0') {
        return false;
    }
    *out = sign * val;
    return true;
}

int main(int argc, char **argv)
{
    const char *sep = "\n";
    int argi = 1;
    long first = 1;
    long incr = 1;
    long last = 1;
    int rem;
    bool printed = false;

    while (argi < argc && argv[argi][0] == '-' &&
           (argv[argi][1] == 's' || strcmp(argv[argi], "--") == 0)) {
        if (strcmp(argv[argi], "--") == 0) {
            argi++;
            break;
        }
        sep = argv[argi][2] != '\0' ? argv[argi] + 2
                                    : (argi + 1 < argc ? argv[++argi] : "\n");
        argi++;
    }

    rem = argc - argi;
    if (rem == 1) {
        if (!parse_long_val(argv[argi], &last)) {
            fprintf(stderr, "seq: invalid integer %s\n", argv[argi]);
            return 1;
        }
    } else if (rem == 2) {
        if (!parse_long_val(argv[argi], &first) || !parse_long_val(argv[argi + 1], &last)) {
            fprintf(stderr, "seq: invalid integer\n");
            return 1;
        }
        incr = (first <= last) ? 1 : -1;
    } else if (rem == 3) {
        if (!parse_long_val(argv[argi], &first) || !parse_long_val(argv[argi + 1], &incr) ||
            !parse_long_val(argv[argi + 2], &last)) {
            fprintf(stderr, "seq: invalid integer\n");
            return 1;
        }
        if (incr == 0) {
            fprintf(stderr, "seq: zero increment\n");
            return 1;
        }
    } else {
        fprintf(stderr, "usage: seq [-s sep] [first [incr]] last\n");
        return 1;
    }

    for (long cur = first; (incr > 0 ? cur <= last : cur >= last); cur += incr) {
        if (printed) {
            fputs(sep, stdout);
        }
        printf("%ld", cur);
        printed = true;
    }
    if (printed) {
        putchar('\n');
    }
    return 0;
}
