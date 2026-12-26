/* ReUnix project code; not part of original Research Unix V7. */
/* /usr/bin/lpq - list the files queued in /usr/spool/lpd. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "v7_sys.h"

#define SPOOL_DIR "/usr/spool/lpd"

int main(void)
{
    int fd;
    struct v7_direct de;
    int n;
    int jobs = 0;

    fd = v7_open(SPOOL_DIR, V7_O_RDONLY);
    if (fd < 0) {
        printf("lpq: cannot open %s (errno %d)\n", SPOOL_DIR, v7_errno);
        return 1;
    }
    while ((n = v7_read(fd, &de, sizeof(de))) == (int)sizeof(de)) {
        char name[15];
        char path[48];
        struct v7_stat st;

        if (de.d_ino == 0)
            continue;
        memcpy(name, de.d_name, 14);
        name[14] = '\0';
        if (strncmp(name, "df", 2) != 0)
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
