/* ReUnix project code; not part of original Research Unix V7. */
/* execve loading: a.out, ELF32 ET_EXEC, PT_INTERP, failures, arg/env layout,
 * signal disposition reset and inherited descriptors. */

#include "process_util.h"

static char *const env_kv[] = { "K=V", NULL };

static void caught_handler(void)
{
}

static int read_all(int fd, char *buf, int cap)
{
    int total = 0;
    while (total < cap - 1) {
        int n = v7_read(fd, buf + total, cap - 1 - total);
        if (n <= 0)
            break;
        total += n;
    }
    buf[total] = '\0';
    return total;
}

static int contains(const char *haystack, const char *needle)
{
    int i;
    int j;
    for (i = 0; haystack[i] != '\0'; i++) {
        j = 0;
        while (needle[j] != '\0' && haystack[i + j] == needle[j])
            j++;
        if (needle[j] == '\0')
            return 1;
    }
    return 0;
}

static int run_exec_capture(const char *path, char *const argv[],
    const char *expect, int *exit_code)
{
    int p[2];
    int pid;
    int st = 0;
    int rc;
    char buf[256];
    int n;

    if (v7_pipe(p) < 0)
        t_fail("pipe for exec capture");
    pid = v7_fork();
    if (pid < 0)
        t_fail("fork exec capture");
    if (pid == 0) {
        int dupfd;
        v7_close(p[0]);
        v7_close(1);
        dupfd = v7_dup(p[1]);
        if (dupfd != 1)
            v7_exit(101);
        if (p[1] != 1)
            v7_close(p[1]);
        v7_execve(path, argv, env_kv);
        v7_exit(102);
    }
    v7_close(p[1]);
    n = read_all(p[0], buf, sizeof(buf));
    v7_close(p[0]);
    rc = v7_wait(&st);
    if (rc != pid) {
        t_fail("exec child was not reaped");
    }
    (void)n;
    if (!contains(buf, expect)) {
        t_fail("exec output marker missing");
    }
    if (exit_code != NULL)
        *exit_code = T_WEXIT(st);
    if (T_WSTATUS(st) != 0)
        t_fail("exec child died by signal");
    return 0;
}

static void check_exec_failure(const char *path, int want_errno, const char *what)
{
    int pid = v7_fork();
    int st = 0;
    int rc;

    if (pid < 0)
        t_fail("fork exec failure case");
    if (pid == 0) {
        char *const av[] = { "bad", NULL };
        v7_errno = 0;
        v7_execve(path, av, env_kv);
        v7_exit(v7_errno == want_errno ? 0 : 1);
    }
    rc = v7_wait(&st);
    if (rc != pid || T_WEXIT(st) != 0)
        t_fail(what);
}

int main(void)
{
    int code = 0;
    int pid;
    int st = 0;
    int rc;

    /* a.out 0407 helper: argv/envp layout and exit status. */
    {
        char *const av[] = { "phaout", "alpha", "beta", NULL };
        run_exec_capture("/bin/phaout", av, "PROC_HELPER_ARGS_OK", &code);
        if (code != 23)
            t_fail("a.out helper exit status");
    }

    /* ELF32 ET_EXEC helper. */
    {
        char *const av[] = { "phelf", "alpha", "beta", NULL };
        run_exec_capture("/bin/phelf", av, "PROC_HELPER_ARGS_OK", &code);
        if (code != 23)
            t_fail("ELF helper exit status");
    }

    /* PT_INTERP path through /usr/lib/ld.so.1. */
    {
        char *const av[] = { "dyntest", NULL };
        run_exec_capture("/usr/bin/dyntest", av, "REUNIX_PT_INTERP_OK", &code);
        if (code != 0)
            t_fail("PT_INTERP program exit status");
    }

    /* Failure modes keep the caller alive and report the V7 error code. */
    check_exec_failure("/no/such/program", T_ENOENT, "exec ENOENT");
    check_exec_failure("/etc/motd", T_EACCES, "exec EACCES");
    {
        int fd = v7_creat("/tmp/badexec", 0755);
        if (fd < 0)
            t_fail("create bad executable");
        v7_write(fd, "not an executable image", 23);
        v7_close(fd);
        check_exec_failure("/tmp/badexec", T_ENOEXEC, "exec ENOEXEC");
        v7_unlink("/tmp/badexec");
    }

    /* Signal handler disposition is reset to default across exec. */
    {
        int p[2];
        char buf[128];
        struct reunix_proc_entry *unused = NULL;
        (void)unused;
        if (v7_pipe(p) < 0)
            t_fail("pipe for exec signal reset");
        pid = v7_fork();
        if (pid < 0)
            t_fail("fork exec signal reset");
        if (pid == 0) {
            char *const av[] = { "phaout", "pause", NULL };
            v7_close(p[0]);
            v7_close(1);
            if (v7_dup(p[1]) != 1)
                v7_exit(103);
            if (p[1] != 1)
                v7_close(p[1]);
            if (t_signal(T_SIGTRM, (int)caught_handler) != 0)
                v7_exit(104);
            v7_execve("/bin/phaout", av, env_kv);
            v7_exit(105);
        }
        v7_close(p[1]);
        {
            int n = v7_read(p[0], buf, sizeof(buf) - 1);
            if (n < 0)
                n = 0;
            buf[n] = '\0';
        }
        v7_close(p[0]);
        if (!contains(buf, "PROC_HELPER_PAUSE_OK")) {
            v7_kill(pid, T_SIGKIL);
            t_fail("exec pause helper did not start");
        }
        if (v7_kill(pid, T_SIGTRM) != 0)
            t_fail("kill exec'd helper");
        rc = v7_wait(&st);
        if (rc != pid || T_WTERMSIG(st) != T_SIGTRM || !T_WIFSIGNALED(st))
            t_fail("exec must reset caught SIGTERM handler to default");
    }

    /* Open descriptors survive exec. */
    {
        int p[2];
        char buf[256];
        if (v7_pipe(p) < 0)
            t_fail("pipe for fd inheritance");
        pid = v7_fork();
        if (pid < 0)
            t_fail("fork fd inheritance");
        if (pid == 0) {
            char *const av[] = { "phaout", "readfd", NULL };
            int fd;
            v7_close(p[0]);
            v7_close(1);
            if (v7_dup(p[1]) != 1)
                v7_exit(106);
            if (p[1] != 1)
                v7_close(p[1]);
            fd = v7_open("/etc/motd", V7_O_RDONLY);
            if (fd < 0)
                v7_exit(107);
            /* The helper reads fd 3; make sure it holds the motd inode. */
            if (fd != 3) {
                if (fd > 3)
                    v7_close(fd);
                v7_exit(108);
            }
            v7_execve("/bin/phaout", av, env_kv);
            v7_exit(109);
        }
        v7_close(p[1]);
        (void)read_all(p[0], buf, sizeof(buf));
        v7_close(p[0]);
        rc = v7_wait(&st);
        if (rc != pid || T_WEXIT(st) != 0 || !contains(buf, "ReUnix")) {
            t_fail("open descriptor not preserved across exec");
        }
    }

    t_ok("REUNIX_PROC_EXEC_OK");
    return 0;
}
