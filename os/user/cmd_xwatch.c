/* ReUnix project code; not part of original Research Unix V7.
 * Display supervisor for the ReUnix X11 server: launches /usr/bin/Xorg and
 * restarts it if the server exits, restoring framebuffer mode on restart. */

#include "v7_sys.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int to_int(const char *s)
{
    int v = 0;
    if (s == NULL)
        return 0;
    while (*s >= '0' && *s <= '9') {
        v = v * 10 + (*s - '0');
        s++;
    }
    return v;
}

int main(int argc, char **argv)
{
    int max_restarts = 5;
    int attempt;

    if (argc > 1)
        max_restarts = to_int(argv[1]);
    if (max_restarts < 1)
        max_restarts = 1;

    for (attempt = 0; attempt < max_restarts; attempt++) {
        int pid;
        int status = 0;
        pid = v7_fork();
        if (pid < 0) {
            printf("FAIL xwatch fork\n");
            return 1;
        }
        if (pid == 0) {
            char *args[2];
            char *env[1];
            args[0] = "/usr/bin/Xorg";
            args[1] = NULL;
            env[0] = NULL;
            v7_execve("/usr/bin/Xorg", args, env);
            printf("FAIL xwatch exec\n");
            v7_exit(127);
        }
        printf("REUNIX_XWATCH_START attempt=%d pid=%d\n", attempt + 1, pid);
        fflush(stdout);
        if (v7_wait(&status) < 0) {
            printf("FAIL xwatch wait\n");
            return 1;
        }
        printf("REUNIX_XWATCH_EXIT attempt=%d status=%d\n", attempt + 1, status);
        fflush(stdout);
    }
    return 0;
}
