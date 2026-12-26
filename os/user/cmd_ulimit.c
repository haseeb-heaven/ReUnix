/* ReUnix project code; not part of original Research Unix V7. */
/*
 * /usr/bin/ulimit - query or set the per-process resource limits that the
 * ReUnix kernel enforces (RLIMIT_NOFILE, RLIMIT_NPROC, RLIMIT_FSIZE).
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "v7_sys.h"
#include "reunix/w5_services.h"

static int query(unsigned int which, unsigned int *cur, unsigned int *max)
{
    struct w5_req req;

    memset(&req, 0, sizeof(req));
    req.op = W5_OP_GETRLIMIT;
    req.a0 = which;
    if (v7_w5sys(&req) < 0)
        return -1;
    *cur = req.out[0];
    *max = req.out[1];
    return 0;
}

static int update(unsigned int which, unsigned int cur, unsigned int max)
{
    struct w5_req req;

    memset(&req, 0, sizeof(req));
    req.op = W5_OP_SETRLIMIT;
    req.a0 = which;
    req.a1 = cur;
    req.a2 = max;
    return v7_w5sys(&req);
}

static void show(const char *label, unsigned int which)
{
    unsigned int cur = 0, max = 0;

    if (query(which, &cur, &max) < 0) {
        printf("%s: error\n", label);
        return;
    }
    printf("%s cur=%u max=%u\n", label, cur, max);
}

int main(int argc, char **argv)
{
    int i;

    if (argc < 2 || strcmp(argv[1], "-a") == 0) {
        show("RLIMIT_NOFILE", W5_RLIMIT_NOFILE);
        show("RLIMIT_NPROC", W5_RLIMIT_NPROC);
        show("RLIMIT_FSIZE", W5_RLIMIT_FSIZE);
        return 0;
    }
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) {
            unsigned int v = (unsigned int)atoi(argv[++i]);
            if (update(W5_RLIMIT_NOFILE, v, v < 20 ? v : 20) < 0) {
                printf("ulimit: cannot set RLIMIT_NOFILE=%u\n", v);
                return 1;
            }
            show("RLIMIT_NOFILE", W5_RLIMIT_NOFILE);
        } else if (strcmp(argv[i], "-u") == 0 && i + 1 < argc) {
            unsigned int v = (unsigned int)atoi(argv[++i]);
            if (update(W5_RLIMIT_NPROC, v, v < 150 ? v : 150) < 0) {
                printf("ulimit: cannot set RLIMIT_NPROC=%u\n", v);
                return 1;
            }
            show("RLIMIT_NPROC", W5_RLIMIT_NPROC);
        } else if (strcmp(argv[i], "-f") == 0 && i + 1 < argc) {
            unsigned int v = (unsigned int)atoi(argv[++i]);
            if (update(W5_RLIMIT_FSIZE, v, 0x7fffffffU) < 0) {
                printf("ulimit: cannot set RLIMIT_FSIZE=%u\n", v);
                return 1;
            }
            show("RLIMIT_FSIZE", W5_RLIMIT_FSIZE);
        } else if (strcmp(argv[i], "-n") == 0) {
            show("RLIMIT_NOFILE", W5_RLIMIT_NOFILE);
        } else if (strcmp(argv[i], "-u") == 0) {
            show("RLIMIT_NPROC", W5_RLIMIT_NPROC);
        } else if (strcmp(argv[i], "-f") == 0) {
            show("RLIMIT_FSIZE", W5_RLIMIT_FSIZE);
        } else {
            printf("usage: ulimit [-a] [-n fd] [-u procs] [-f fsize]\n");
            return 1;
        }
    }
    printf("ULIMIT_OK\n");
    return 0;
}
