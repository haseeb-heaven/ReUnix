/* ReUnix project code; not part of original Research Unix V7. */
/* Process creation, parent/child identity, wait status and exit status. */

#include "process_util.h"

static int wait_one(int *status)
{
    int st = 0;
    int pid = v7_wait(&st);
    if (status != NULL)
        *status = st;
    return pid;
}

int main(void)
{
    int st = 0;
    int pid;
    int rc;
    int parent = v7_getpid();
    int i;

    if (parent <= 1)
        t_fail("getpid/init sanity");
    if (t_getppid() < 1)
        t_fail("getppid sanity");

    rc = v7_wait(&st);
    if (rc != -1 || v7_errno != T_ECHILD)
        t_fail("wait with no children must fail ECHILD");

    /* Simple child + exit status. */
    pid = v7_fork();
    if (pid < 0)
        t_fail("fork failed");
    if (pid == 0) {
        if (v7_getpid() == parent || t_getppid() != parent)
            v7_exit(99);
        v7_exit(42);
    }
    rc = wait_one(&st);
    if (rc != pid)
        t_fail("wait returned wrong child pid");
    if (T_WEXIT(st) != 42 || T_WSTATUS(st) != 0)
        t_fail("wait status for exit(42)");

    /* exit() keeps only the low 8 bits of its argument. */
    pid = v7_fork();
    if (pid < 0)
        t_fail("fork for exit masking");
    if (pid == 0)
        v7_exit(300);
    rc = wait_one(&st);
    if (rc != pid || T_WEXIT(st) != 44 || T_WSTATUS(st) != 0)
        t_fail("exit status masking (300 -> 44)");

    /* Several children with distinct status values. */
    {
        int pids[6];
        int statuses[6];
        int seen[6];

        for (i = 0; i < 6; i++)
            seen[i] = 0;
        for (i = 0; i < 6; i++) {
            pids[i] = v7_fork();
            if (pids[i] < 0)
                t_fail("fork burst");
            if (pids[i] == 0)
                v7_exit(i + 10);
        }
        for (i = 0; i < 6; i++) {
            int j;
            int code;
            rc = wait_one(&st);
            if (rc < 0)
                t_fail("wait for burst child");
            for (j = 0; j < 6; j++) {
                if (pids[j] == rc) {
                    if (seen[j])
                        t_fail("duplicate wait for pid");
                    seen[j] = 1;
                    code = T_WEXIT(st);
                    if (code != j + 10)
                        t_fail("burst child exit status");
                }
            }
            statuses[0] = st;
        }
        for (i = 0; i < 6; i++)
            if (!seen[i])
                t_fail("burst child not reaped");
        (void)statuses;
    }

    /* Unique PIDs and increasing IDs across sequential forks. */
    {
        int last = 0;
        for (i = 0; i < 5; i++) {
            pid = v7_fork();
            if (pid < 0)
                t_fail("sequential fork");
            if (pid == 0)
                v7_exit(0);
            if (pid <= last)
                t_fail("child pid not monotonic");
            last = pid;
            rc = wait_one(&st);
            if (rc != pid || T_WEXIT(st) != 0)
                t_fail("sequential child wait");
        }
    }

    t_ok("REUNIX_PROC_FORK_WAIT_OK");
    return 0;
}
