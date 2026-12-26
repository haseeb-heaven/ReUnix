/* ReUnix project code; not part of original Research Unix V7. */
/* /usr/bin/lprm - remove a queued print job (or all jobs) from the spool. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "v7_sys.h"

#define SPOOL_DIR "/usr/spool/lpd"

static int read_dir_record(int fd, struct v7_direct *de)
{
    int n = v7_read(fd, de, (int)sizeof(*de));
    return n == (int)sizeof(*de);
}

static int job_name(const struct v7_direct *de, char *name, int cap)
{
    int i = 0;

    while (i + 1 < cap && i < 14 && de->d_name[i] != '\0') {
        name[i] = de->d_name[i];
        i++;
    }
    name[i] = '\0';
    return strncmp(name, "df", 2) == 0;
}

static int remove_all(void)
{
    int fd = v7_open(SPOOL_DIR, V7_O_RDONLY);
    struct v7_direct de;
    int removed = 0;

    if (fd < 0) {
        printf("lprm: cannot open %s\n", SPOOL_DIR);
        return 1;
    }
    while (read_dir_record(fd, &de)) {
        char name[15];
        char path[64];

        if (de.d_ino == 0 || !job_name(&de, name, (int)sizeof(name)))
            continue;
        snprintf(path, sizeof(path), "%s/%s", SPOOL_DIR, name);
        if (v7_unlink(path) == 0)
            removed++;
    }
    v7_close(fd);
    printf("LP_REMOVED_ALL n=%d\n", removed);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "-") != 0) {
        char path[64];

        snprintf(path, sizeof(path), "%s/%s", SPOOL_DIR, argv[1]);
        if (v7_unlink(path) < 0) {
            printf("lprm: cannot remove %s (errno %d)\n", argv[1], v7_errno);
            return 1;
        }
        printf("LP_REMOVED %s\n", argv[1]);
        return 0;
    }
    return remove_all();
}
