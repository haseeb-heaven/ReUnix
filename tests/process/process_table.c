/* ReUnix project code; not part of original Research Unix V7. */
/* Process-table exhaustion, MAXUPRC enforcement, slot recovery, orphan reparent
 * and shared file-reference survival across a full fork burst. */

#include "process_util.h"

static void pause_forever(void)
{
    for (;;)
        (void)t_pause();
}

static void kill_and_reap(int *pids, int n)
{
    int i;
    int st = 0;
    int rc;

    for (i = 0; i < n; i++) {
        if (v7_kill(pids[i], T_SIGKIL) < 0 && v7_errno != T_ESRCH)
            t_fail("kill spawned child");
    }
    for (i = 0; i < n; i++) {
        rc = v7_wait(&st);
        if (rc < 0)
            t_fail("reap spawned child");
        if (!T_WIFSIGNALED(st) || T_WTERMSIG(st) != T_SIGKIL)
            t_fail("spawned child did not die from SIGKILL");
    }
}

int main(void)
{
    int pids[170];
    int n = 0;
    int pid;
    int st = 0;
    int rc;
    int i;

    /* Root can fill the process table; fork fails with EAGAIN at the limit. */
    for (;;) {
        pid = v7_fork();
        if (pid < 0) {
            if (v7_errno != T_EAGAIN)
                t_fail("fork at process limit must fail EAGAIN");
            break;
        }
        if (pid == 0)
            pause_forever();
        if (n >= (int)(sizeof(pids) / sizeof(pids[0])))
            t_fail("process table larger than expected");
        pids[n++] = pid;
    }
    if (n < 100 || n > 150)
        t_fail("unexpected root process-table capacity");
    {
        struct reunix_proc_table table;
        t_get_procs(&table);
        if (table.count < 32)
            t_fail("GET_PROCS count at exhaustion");
    }
    /* Every child shares the parent's stdin/stdout/stderr; after the burst,
     * the parent's descriptors must still reach the console (f_count must not
     * overflow and prematurely close the underlying file structures). */
    t_write(1, "TABLE_STDOUT_ALIVE\n");
    kill_and_reap(pids, n);

    /* A slot freed by wait is reusable immediately. */
    pid = v7_fork();
    if (pid < 0)
        t_fail("fork after process-table recovery");
    if (pid == 0)
        v7_exit(7);
    rc = v7_wait(&st);
    if (rc != pid || T_WEXIT(st) != 7)
        t_fail("post-recovery child status");

    /* Non-root processes are limited by MAXUPRC (25). */
    pid = v7_fork();
    if (pid < 0)
        t_fail("fork MAXUPRC probe");
    if (pid == 0) {
        int cpids[64];
        int cn = 0;
        if (v7_setuid(1000) < 0)
            v7_exit(1);
        for (;;) {
            int cpid = v7_fork();
            if (cpid < 0) {
                if (v7_errno != T_EAGAIN)
                    v7_exit(2);
                break;
            }
            if (cpid == 0)
                pause_forever();
            if (cn >= 63)
                v7_exit(3);
            cpids[cn++] = cpid;
        }
        kill_and_reap(cpids, cn);
        v7_exit(cn == 25 ? 0 : 4);
    }
    rc = v7_wait(&st);
    if (rc != pid || T_WEXIT(st) != 0)
        t_fail("MAXUPRC limit probe");

    /* A child orphaned by its parent's exit is reparented to init (pid 1). */
    {
        int p[2];
        int grandchild = 0;
        if (v7_pipe(p) < 0)
            t_fail("pipe orphan");
        pid = v7_fork();
        if (pid < 0)
            t_fail("fork orphan parent");
        if (pid == 0) {
            int gc;
            v7_close(p[0]);
            gc = v7_fork();
            if (gc < 0)
                v7_exit(1);
            if (gc == 0)
                pause_forever();
            v7_write(p[1], &gc, sizeof(gc));
            v7_exit(0);
        }
        v7_close(p[1]);
        rc = v7_read(p[0], &grandchild, sizeof(grandchild));
        v7_close(p[0]);
        if (rc != (int)sizeof(grandchild))
            t_fail("read orphan grandchild pid");
        rc = v7_wait(&st);
        if (rc != pid || T_WEXIT(st) != 0)
            t_fail("orphan parent wait");
        {
            struct reunix_proc_table table;
            const struct reunix_proc_entry *e = NULL;
            for (i = 0; i < 2000; i++) {
                t_get_procs(&table);
                e = t_find_proc(&table, grandchild);
                if (e != NULL && e->ppid == 1)
                    break;
            }
            if (e == NULL || e->ppid != 1)
                t_fail("orphan not reparented to init");
        }
        v7_kill(grandchild, T_SIGKIL);
    }

    t_ok("REUNIX_PROC_TABLE_OK");
    return 0;
}
