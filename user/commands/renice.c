/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of renice(1). */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
#include <v7_sys.h>
#define platform_setprio(pid, prio) v7_setprio((pid), (prio))
#else
#include <sys/resource.h>
#define platform_setprio(pid, prio) setpriority(PRIO_PROCESS, (id_t)(pid), (prio))
#endif

int main(int argc, char **argv)
{
    const char *priority_arg;
    int priority;
    int status = 0;

    if (argc < 3) {
        fprintf(stderr, "usage: renice priority pid ...\n");
        return 1;
    }
    priority_arg = argv[1];
    if (priority_arg[0] == '-') {
        priority_arg++;
    }
    priority = atoi(priority_arg);
    for (int i = 2; i < argc; i++) {
        int pid = atoi(argv[i]);
        if (platform_setprio(pid, priority) != 0) {
            fprintf(stderr, "renice: pid %d failed\n", pid);
            status = 1;
        }
    }
    return status;
}
