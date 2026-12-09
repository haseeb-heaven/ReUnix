/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of ps(1) over the ReUnix process table. */

#include <stdio.h>
#include <string.h>

#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ != 0
#include <unistd.h>
#endif

#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
#include <v7_sys.h>
#include "reunix/v7_devices.h"

static char state_char(int state)
{
    switch (state) {
    case 1: return 'S'; /* SSLEEP */
    case 2: return 'W'; /* SWAIT */
    case 3: return 'R'; /* SRUN */
    case 4: return 'I'; /* SIDL */
    case 5: return 'Z'; /* SZOMB */
    case 6: return 'T'; /* SSTOP */
    default: return '?';
    }
}
#endif

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;

#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
    struct reunix_proc_table table;
    int fd = v7_open("/dev/fb0", V7_O_RDONLY);

    if (fd < 0 || v7_ioctl(fd, REUNIX_FB_IOCTL_GET_PROCS, &table) != 0) {
        fprintf(stderr, "ps: cannot read the process table\n");
        return 1;
    }
    v7_close(fd);

    printf(" PID PPID USER       STAT PRI NICE CPU COMMAND\n");
    for (unsigned int i = 0; i < table.count; i++) {
        const struct reunix_proc_entry *entry = &table.entries[i];
        printf("%4d %4d %-10s %c    %3d %4d %3u %s\n",
               (int)entry->pid, (int)entry->ppid,
               entry->uid == 0 ? "root" : "user",
               state_char(entry->state), (int)entry->pri, (int)entry->nice,
               (unsigned int)entry->cpu, entry->name);
    }
    return 0;
#else
    printf(" PID PPID USER       STAT COMMAND\n");
    printf("%4d %4d %-10.10s R    ps\n", (int)getpid(), (int)getppid(),
           getuid() == 0 ? "root" : "user");
    return 0;
#endif
}
