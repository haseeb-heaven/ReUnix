/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of getconf(1). */

#include <stdio.h>
#include <string.h>
#include <limits.h>

struct conf_entry {
    const char *name;
    long value;
};

static const struct conf_entry conf_table[] = {
    { "_POSIX_VERSION", 200809L },
    { "_POSIX2_VERSION", 200809L },
    { "_POSIX_ARG_MAX", 5120L },
    { "_POSIX_CHILD_MAX", 25L },
    { "_POSIX_LINK_MAX", 127L },
    { "_POSIX_MAX_CANON", 255L },
    { "_POSIX_MAX_INPUT", 255L },
    { "_POSIX_NAME_MAX", 14L },
    { "_POSIX_NGROUPS_MAX", 0L },
    { "_POSIX_OPEN_MAX", 20L },
    { "_POSIX_PATH_MAX", 256L },
    { "_POSIX_PIPE_BUF", 4096L },
    { "_POSIX_STREAM_MAX", 8L },
    { "_POSIX_TZNAME_MAX", 3L },
    { "_POSIX_CLOCKRES_MIN", 1000000L },
    { "LOGNAME_MAX", 8L },
    { "NAME_MAX", 14L },
    { "PATH_MAX", 256L },
    { "OPEN_MAX", 20L },
    { NULL, 0L }
};

int main(int argc, char **argv)
{
    int i;

    if (argc < 2) {
        fprintf(stderr, "getconf: usage: getconf name [path]\n");
        return 1;
    }
    for (i = 1; i < argc; i++) {
        const struct conf_entry *e;
        if (strcmp(argv[i], "-a") == 0) {
            for (e = conf_table; e->name != NULL; e++)
                printf("%s %ld\n", e->name, e->value);
            return 0;
        }
    }
    for (i = 1; i < argc; i++) {
        const struct conf_entry *e;
        if (strchr(argv[i], '_') == NULL && argv[i + 1] != NULL)
            continue;
        for (e = conf_table; e->name != NULL; e++) {
            if (strcmp(e->name, argv[i]) == 0) {
                printf("%ld\n", e->value);
                return 0;
            }
        }
        fprintf(stderr, "getconf: unsupported name %s\n", argv[i]);
        return 1;
    }
    return 0;
}
