/* ReUnix project code; not part of original Research Unix V7. */
/* /usr/bin/lpq - list the files queued in /usr/spool/lpd. */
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

static int collect_name(const struct v7_direct *de, char *name, int cap)
{
    int i = 0;

    while (i + 1 < cap && i < 14 && de->d_name[i] != '\0') {
        name[i] = de->d_name[i];
        i++;
    }
    name[i] = '\0';
    return strncmp(name, "df", 2) == 0;
}

int main(void)
{
    int fd;
    struct v7_direct de;
    int jobs = 0;

    fd = v7_open(SPOOL_DIR, V7_O_RDONLY);
    if (fd < 0) {
        printf("lpq: cannot open %s (errno %d)\n", SPOOL_DIR, v7_errno);
        return 1;
    }
    while (read_dir_record(fd, &de)) {
        char name[15];
        char path[48];
        struct v7_stat st;

        if (de.d_ino == 0 || !collect_name(&de, name, (int)sizeof(name)))
            continue;
        snprintf(path, sizeof(path), "%s/%s", SPOOL_DIR, name);
        if (v7_stat(path, &st) < 0)
            continue;
        printf("LP_JOB %s bytes=%d\n", name, (int)st.st_size);
        jobs++;
    }
    v7_close(fd);
    printf("LP_JOBS n=%d\n", jobs);
    return 0;
}
