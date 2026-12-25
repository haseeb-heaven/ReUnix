/* ReUnix project code; not part of original Research Unix V7. */
/* Signal delivery, handler return, default actions, alarm, EINTR, invalid PIDs. */

#include "process_util.h"

static volatile int sig_hits;
static volatile int sig_last;

static void count_handler(void)
{
    sig_hits++;
}

static void alarm_handler(void)
{
    sig_hits++;
    sig_last = T_SIGCLK;
}

int main(void)
{
    int pid;
    int st = 0;
    int rc;
    int i;

    /* Invalid signal operations. */
    if (t_signal(0, (int)count_handler) != -1 || v7_errno != T_EINVAL)
        t_fail("signal(0) must fail EINVAL");
    if (t_signal(T_SIGKIL, (int)count_handler) != -1 || v7_errno != T_EINVAL)
        t_fail("signal(SIGKILL) must fail EINVAL");
    if (t_signal(99, (int)count_handler) != -1 || v7_errno != T_EINVAL)
        t_fail("signal(99) must fail EINVAL");
    rc = v7_kill(29999, T_SIGTRM);
    if (rc != -1 || v7_errno != T_ESRCH)
        t_fail("kill nonexistent pid must fail ESRCH");
    rc = v7_kill(v7_getpid(), 0);
    if (rc != 0)
        t_fail("kill self signal 0 baseline");

    /* Self-delivered signal invokes the handler and returns to the caller. */
    sig_hits = 0;
    if (t_signal(T_SIGINT, (int)count_handler) == -1)
        t_fail("install SIGINT handler");
    if (v7_kill(v7_getpid(), T_SIGINT) != 0)
        t_fail("kill self SIGINT");
    if (sig_hits != 1)
        t_fail("handler was not invoked exactly once");

    /* Default action after handler reset: child dies with SIGINT status. */
    pid = v7_fork();
    if (pid < 0)
        t_fail("fork signal default");
    if (pid == 0) {
        sig_hits = 0;
        t_signal(T_SIGINT, (int)count_handler);
        v7_kill(v7_getpid(), T_SIGINT);
        if (sig_hits != 1)
            v7_exit(70);
        v7_kill(v7_getpid(), T_SIGINT);
        v7_exit(77);
    }
    rc = v7_wait(&st);
    if (rc != pid || !T_WIFSIGNALED(st) || T_WTERMSIG(st) != T_SIGINT)
        t_fail("handler reset to default after delivery");

    /* Parent-delivered default SIGTERM terminates a paused child. */
    pid = v7_fork();
    if (pid < 0)
        t_fail("fork SIGTERM");
    if (pid == 0) {
        for (;;)
            (void)t_pause();
    }
    if (v7_kill(pid, T_SIGTRM) != 0)
        t_fail("kill child SIGTERM");
    rc = v7_wait(&st);
    if (rc != pid || T_WTERMSIG(st) != T_SIGTRM || !T_WIFSIGNALED(st))
        t_fail("SIGTERM default termination status");

    /* SIGKILL terminates uncatchably. */
    pid = v7_fork();
    if (pid < 0)
        t_fail("fork SIGKILL");
    if (pid == 0) {
        t_signal(T_SIGKIL, 1);
        for (;;)
            (void)t_pause();
    }
    if (v7_kill(pid, T_SIGKIL) != 0)
        t_fail("kill child SIGKILL");
    rc = v7_wait(&st);
    if (rc != pid || T_WTERMSIG(st) != T_SIGKIL || !T_WIFSIGNALED(st))
        t_fail("SIGKILL status");

    /* Ignored SIGTERM leaves the child alive; SIGKILL still works. */
    {
        int ready[2];
        char byte;
        if (v7_pipe(ready) < 0)
            t_fail("pipe for ignore sync");
        pid = v7_fork();
        if (pid < 0)
            t_fail("fork ignored signal");
        if (pid == 0) {
            v7_close(ready[0]);
            if (t_signal(T_SIGTRM, 1) != 0)
                v7_exit(71);
            v7_write(ready[1], "R", 1);
            for (;;)
                (void)t_pause();
        }
        v7_close(ready[1]);
        if (v7_read(ready[0], &byte, 1) != 1)
            t_fail("ignore child readiness");
        v7_close(ready[0]);
        if (v7_kill(pid, T_SIGTRM) != 0)
            t_fail("kill ignored child");
    }
    t_delay(1);
    {
        struct reunix_proc_table table;
        const struct reunix_proc_entry *e;
        t_get_procs(&table);
        e = t_find_proc(&table, pid);
        if (e == NULL || e->state == T_PROC_SZOMB)
            t_fail("ignored SIGTERM killed the child");
    }
    if (v7_kill(pid, T_SIGKIL) != 0)
        t_fail("kill ignored child SIGKILL");
    rc = v7_wait(&st);
    if (rc != pid || T_WTERMSIG(st) != T_SIGKIL)
        t_fail("ignored child status");

    /* kill on an already reaped PID fails ESRCH. */
    rc = v7_kill(pid, T_SIGTRM);
    if (rc != -1 || v7_errno != T_ESRCH)
        t_fail("kill reaped pid must fail ESRCH");

    /* Alarm signal. */
    sig_hits = 0;
    sig_last = 0;
    if (t_signal(T_SIGCLK, (int)alarm_handler) == -1)
        t_fail("install SIGCLK handler");
    if (t_alarm(1) < 0)
        t_fail("alarm(1)");
    i = 0;
    while (sig_hits == 0 && i < 4000) {
        (void)t_pause();
        i++;
    }
    if (sig_hits == 0 || sig_last != T_SIGCLK)
        t_fail("alarm did not deliver SIGCLK");

    /* Signal interrupts a blocking pipe read with EINTR. */
    {
        int p[2];
        if (v7_pipe(p) < 0)
            t_fail("pipe for EINTR");
        pid = v7_fork();
        if (pid < 0)
            t_fail("fork EINTR reader");
        if (pid == 0) {
            char c;
            int n;
            v7_close(p[1]);
            sig_hits = 0;
            if (t_signal(T_SIGTRM, (int)count_handler) == -1)
                v7_exit(72);
            n = v7_read(p[0], &c, 1);
            if (n != -1 || v7_errno != T_EINTR)
                v7_exit(73);
            if (sig_hits != 1)
                v7_exit(74);
            v7_exit(33);
        }
        v7_close(p[0]);
        t_delay(1);
        if (v7_kill(pid, T_SIGTRM) != 0)
            t_fail("kill blocked reader");
        rc = v7_wait(&st);
        if (rc != pid || T_WEXIT(st) != 33)
            t_fail("EINTR reader child status");
        v7_close(p[1]);
    }

    t_ok("REUNIX_PROC_SIGNALS_OK");
    return 0;
}
