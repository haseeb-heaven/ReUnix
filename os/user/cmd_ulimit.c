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
    unsigned int cur = 0;
    unsigned int max = 0;

    if (query(which, &cur, &max) < 0) {
        printf("%s: error\n", label);
        return;
    }
    printf("%s cur=%u max=%u\n", label, cur, max);
}

static void show_all(void)
{
    show("RLIMIT_NOFILE", W5_RLIMIT_NOFILE);
    show("RLIMIT_NPROC", W5_RLIMIT_NPROC);
    show("RLIMIT_FSIZE", W5_RLIMIT_FSIZE);
}

static int option_limit(char opt)
{
    if (opt == 'n')
        return W5_RLIMIT_NOFILE;
    if (opt == 'u')
        return W5_RLIMIT_NPROC;
    return W5_RLIMIT_FSIZE;
}

static const char *option_label(char opt)
{
    if (opt == 'n')
        return "RLIMIT_NOFILE";
    if (opt == 'u')
        return "RLIMIT_NPROC";
    return "RLIMIT_FSIZE";
}

static int apply_option(char opt, int value)
{
    unsigned int v = (unsigned int)value;
    unsigned int max = 0x7fffffffU;

    if (opt == 'n' && v < 20)
        max = v;
    else if (opt == 'u' && v < 150)
        max = v;
    if (update((unsigned int)option_limit(opt), v, max) < 0) {
        printf("ulimit: cannot set -%c=%u\n", opt, v);
        return -1;
    }
    show(option_label(opt), (unsigned int)option_limit(opt));
    return 0;
}

static int is_limit_option(char opt)
{
    return opt == 'n' || opt == 'u' || opt == 'f';
}

int main(int argc, char **argv)
{
    if (argc < 2 || strcmp(argv[1], "-a") == 0) {
        show_all();
        return 0;
    }
    {
        int i = 1;
        while (i < argc) {
            char opt;
            if (argv[i][0] != '-' || !is_limit_option(argv[i][1])) {
                printf("usage: ulimit [-a] [-n fd] [-u procs] [-f fsize]\n");
                return 1;
            }
            opt = argv[i][1];
            if (i + 1 < argc) {
                if (apply_option(opt, atoi(argv[i + 1])) < 0)
                    return 1;
                i += 2;
            } else {
                show(option_label(opt), (unsigned int)option_limit(opt));
                i++;
            }
        }
    }
    printf("ULIMIT_OK\n");
    return 0;
}
