/* ReUnix project code; not part of original Research Unix V7. */
/* Stack growth, per-process address spaces and kernel-stack isolation under
 * concurrent scheduling. */

#include "process_util.h"

#define RECURSE_DEPTH 200

static int recurse(int depth, int seed)
{
    volatile unsigned char buf[256];
    int i;
    int before = 0;
    int after = 0;
    int r;

    for (i = 0; i < 256; i++) {
        buf[i] = (unsigned char)((seed + depth + i) & 0xff);
        before += buf[i];
    }
    if (depth == 0)
        return before;
    r = recurse(depth - 1, seed + 1);
    for (i = 0; i < 256; i++)
        after += buf[i];
    if (after != before)
        return -1000000;
    if (r < 0)
        return r;
    return r + depth;
}

static int expected_sum(int depth)
{
    return 32640 + depth * (depth + 1) / 2;
}

static volatile int shared_counter;

static void storm_child(void)
{
    int pid = v7_getpid();
    int ppid = t_getppid();
    int i;

    for (i = 0; i < 300; i++) {
        volatile int local = pid ^ (i * 3);
        shared_counter = i;
        if (v7_getpid() != pid || t_getppid() != ppid)
            v7_exit(1);
        if (shared_counter != i)
            v7_exit(2);
        if (local != (pid ^ (i * 3)))
            v7_exit(3);
    }
    v7_exit(0);
}

int main(void)
{
    /* pid unused */
    int st = 0;
    int rc;
    int i;
    int want = expected_sum(RECURSE_DEPTH);

    {
        int got = recurse(RECURSE_DEPTH, 11);
        if (got != want) {
            t_write(2, "recurse got=");
            t_print_int(2, got);
            t_write(2, " want=");
            t_print_int(2, want);
            t_write(2, "\n");
            t_fail("stack growth recursion");
        }
    }

    /* Four concurrent processes all grow their own stacks. */
    {
        int pids[4];
        for (i = 0; i < 4; i++) {
            pids[i] = v7_fork();
            if (pids[i] < 0)
                t_fail("fork stack growth");
            if (pids[i] == 0) {
                int r = recurse(RECURSE_DEPTH, 20 + i);
                v7_exit(r == want ? 0 : 1);
            }
        }
        for (i = 0; i < 4; i++) {
            rc = v7_wait(&st);
            if (rc < 0 || T_WEXIT(st) != 0)
                t_fail("concurrent stack growth child");
        }
        (void)pids;
    }

    /* Eight processes repeatedly cross syscall and context-switch boundaries. */
    {
        int pids[8];
        for (i = 0; i < 8; i++) {
            pids[i] = v7_fork();
            if (pids[i] < 0)
                t_fail("fork storm");
            if (pids[i] == 0)
                storm_child();
        }
        for (i = 0; i < 8; i++) {
            rc = v7_wait(&st);
            if (rc < 0 || T_WEXIT(st) != 0)
                t_fail("storm child");
        }
        (void)pids;
    }

    /* Syscall burst with a local array verifies per-process kernel stack reuse. */
    for (i = 0; i < 2000; i++) {
        volatile int scratch[16];
        scratch[0] = i;
        if (v7_getpid() <= 0)
            t_fail("syscall burst getpid");
        if (scratch[0] != i)
            t_fail("kernel stack clobbered local data");
    }

    t_ok("REUNIX_PROC_STACK_OK");
    return 0;
}
