/* ReUnix project code; not part of original Research Unix V7.
 * Test helper: run a program as a chosen uid/gid from the V7 shell. */

#include <stdio.h>
#include <stdlib.h>

#include <v7_sys.h>

int main(int argc, char **argv)
{
    int uid;
    int gid;
    int i;
    char *child_argv[32];

    if (argc < 4) {
        fprintf(stderr, "usage: sec_as uid gid program [args...]\n");
        return 2;
    }
    uid = atoi(argv[1]);
    gid = atoi(argv[2]);
    if (v7_setgid(gid) != 0 || v7_setuid(uid) != 0) {
        fprintf(stderr, "sec_as: cannot drop privileges\n");
        return 125;
    }
    for (i = 3; i < argc && i - 3 < 31; i++) {
        child_argv[i - 3] = argv[i];
    }
    child_argv[i - 3] = NULL;
    v7_execve(child_argv[0], child_argv, environ);
    fprintf(stderr, "sec_as: cannot exec %s\n", child_argv[0]);
    return 127;
}
