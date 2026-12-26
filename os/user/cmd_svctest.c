/* ReUnix project code; not part of original Research Unix V7. */
/*
 * /usr/bin/svctest - small deterministic service used by the supervisor
 * tests. It prints a start line, stays alive for <life_ms> (forever when 0),
 * then exits with <code>.
 */
#include <stdio.h>
#include <stdlib.h>
#include "v7_sys.h"

int main(int argc, char **argv)
{
    int life = argc > 1 ? atoi(argv[1]) : 0;
    int code = argc > 2 ? atoi(argv[2]) : 0;

    printf("SVCCHILD_START pid=%d life=%d code=%d\n", v7_getpid(), life, code);
    if (life <= 0) {
        for (;;)
            v7_poll(0, 0, 60000);
    }
    v7_poll(0, 0, life);
    printf("SVCCHILD_EXIT pid=%d code=%d\n", v7_getpid(), code);
    return code;
}
