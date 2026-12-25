/* ReUnix project code; not part of original Research Unix V7. */
/* Shared helpers for the ReUnix process-model QEMU tests. */

#ifndef REUNIX_PROCESS_UTIL_H
#define REUNIX_PROCESS_UTIL_H

#include <v7_sys.h>
#include <reunix/v7_devices.h>

extern int v7_errno;

#define T_EPERM   1
#define T_ENOENT  2
#define T_ESRCH   3
#define T_EINTR   4
#define T_EIO     5
#define T_E2BIG   7
#define T_ENOEXEC 8
#define T_EBADF   9
#define T_ECHILD  10
#define T_EAGAIN  11
#define T_ENOMEM  12
#define T_EACCES  13
#define T_EFAULT  14
#define T_EINVAL  22
#define T_ENFILE  23
#define T_EMFILE  24

int t_signal(int signo, int fun);
int t_alarm(int seconds);
int t_pause(void);
int t_getppid(void);

#define T_SIGHUP   1
#define T_SIGINT   2
#define T_SIGQUIT  3
#define T_SIGKIL   9
#define T_SIGPIPE  13
#define T_SIGCLK   14
#define T_SIGTRM   15

#define T_WSTATUS(st) ((st) & 0377)
#define T_WIFSIGNALED(st) (T_WSTATUS(st) != 0 && (T_WSTATUS(st) & 0177) != 0)
#define T_WTERMSIG(st) (T_WSTATUS(st) & 0177)
#define T_WEXIT(st) (((st) >> 8) & 0377)

#define T_PROC_SSLEEP 1
#define T_PROC_SRUN   3
#define T_PROC_SIDL   4
#define T_PROC_SZOMB  5
#define T_PROC_SSTOP  6

static inline int t_strlen(const char *s)
{
    int n = 0;
    while (s[n] != '\0')
        n++;
    return n;
}

static inline void t_write(int fd, const char *s)
{
    v7_write(fd, s, t_strlen(s));
}

static inline int t_streq(const char *a, const char *b)
{
    int i = 0;
    while (a[i] != '\0' || b[i] != '\0') {
        if (a[i] != b[i])
            return 0;
        i++;
    }
    return 1;
}


static inline void t_print_int(int fd, int value)
{
    char buf[16];
    int i = 0;
    unsigned int v;
    if (value < 0) {
        v7_write(fd, "-", 1);
        v = (unsigned int)(-value);
    } else {
        v = (unsigned int)value;
    }
    if (v == 0) {
        v7_write(fd, "0", 1);
        return;
    }
    while (v > 0 && i < 15) {
        buf[i++] = (char)('0' + (v % 10));
        v /= 10;
    }
    while (i > 0)
        v7_write(fd, &buf[--i], 1);
}

static inline void t_fail(const char *what)
{
    t_write(2, "PROCESS_TEST_FAIL ");
    t_write(2, what);
    t_write(2, "\n");
    v7_exit(1);
}

static inline void t_ok(const char *marker)
{
    t_write(1, marker);
    t_write(1, "\n");
}

static inline int t_get_procs(struct reunix_proc_table *table)
{
    int fd = v7_open("/dev/fb0", V7_O_RDONLY);
    int rc;

    if (fd < 0)
        t_fail("open /dev/fb0 for process table");
    rc = v7_ioctl(fd, REUNIX_FB_IOCTL_GET_PROCS, table);
    v7_close(fd);
    if (rc != 0)
        t_fail("GET_PROCS ioctl");
    return 0;
}

static inline const struct reunix_proc_entry *t_find_proc(
    const struct reunix_proc_table *table, int pid)
{
    unsigned int i;

    for (i = 0; i < table->count; i++)
        if (table->entries[i].pid == pid)
            return &table->entries[i];
    return NULL;
}

static volatile int t_alarm_signal_seen;

static void t_alarm_handler(void)
{
    t_alarm_signal_seen++;
}

static inline void t_delay(int seconds)
{
    t_alarm_signal_seen = 0;
    if (t_signal(T_SIGCLK, (int)t_alarm_handler) < 0)
        t_fail("install SIGCLK handler for delay");
    t_alarm(seconds);
    while (t_alarm_signal_seen == 0)
        (void)t_pause();
}

#endif
