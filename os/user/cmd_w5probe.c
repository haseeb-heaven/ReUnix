/* ReUnix project code; not part of original Research Unix V7. */
/*
 * /usr/bin/w5probe - in-guest self test for the W5 kernel interfaces:
 * device inventory, resource-limit enforcement, PC speaker driver and the
 * parallel printer driver. Prints one PASS/FAIL marker per check.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "v7_sys.h"
#include "reunix/w5_services.h"

static int test_devinfo(void)
{
    struct w5_devinfo info;
    struct w5_req req;
    unsigned int i;
    unsigned int present = 0;

    memset(&info, 0, sizeof(info));
    memset(&req, 0, sizeof(req));
    req.op = W5_OP_DEVINFO;
    req.buf = &info;
    req.len = (unsigned int)sizeof(info);
    if (v7_w5sys(&req) < 0) {
        printf("W5_DEVINFO_FAIL errno=%d\n", v7_errno);
        return 1;
    }
    for (i = 0; i < info.count; i++)
        if (info.dev[i].present)
            present++;
    printf("W5_DEVINFO_OK count=%u present=%u\n", info.count, present);
    for (i = 0; i < info.count; i++)
        printf("W5_DEV %-8s %-8s present=%u major=%u minor=%u %s\n",
               info.dev[i].name, info.dev[i].cls, info.dev[i].present,
               info.dev[i].major, info.dev[i].minor, info.dev[i].detail);
    return (info.count >= 9 && present >= 8) ? 0 : 1;
}

static int test_nofile(void)
{
    struct w5_req req;
    int fds[8];
    int n = 0;
    int i;
    int rc = 0;

    memset(&req, 0, sizeof(req));
    req.op = W5_OP_SETRLIMIT;
    req.a0 = W5_RLIMIT_NOFILE;
    req.a1 = 5;
    req.a2 = 5;
    if (v7_w5sys(&req) < 0) {
        printf("W5_NOFILE_FAIL setrlimit errno=%d\n", v7_errno);
        return 1;
    }
    for (i = 0; i < 5; i++) {
        int fd = v7_open("/dev/null", V7_O_RDONLY);
        if (fd < 0) {
            if (n == 0)
                printf("W5_NOFILE_OPEN_ERR errno=%d\n", v7_errno);
            break;
        }
        fds[n++] = fd;
    }
    for (i = 0; i < n; i++)
        v7_close(fds[i]);
    if (n != 2) {
        printf("W5_NOFILE_FAIL opened=%d expected=2 (fds 0-2 already in use)\n", n);
        rc = 1;
    } else {
        printf("W5_NOFILE_OK limit=5 opened=2 refused=1\n");
    }
    memset(&req, 0, sizeof(req));
    req.op = W5_OP_SETRLIMIT;
    req.a0 = W5_RLIMIT_NOFILE;
    req.a1 = 20;
    req.a2 = 20;
    v7_w5sys(&req);
    return rc;
}

static int test_nproc(void)
{
    struct w5_req req;
    int pid;
    int pid2;
    int st = 0;
    int rc = 0;

    memset(&req, 0, sizeof(req));
    req.op = W5_OP_GETPROCS;
    if (v7_w5sys(&req) < 0) {
        printf("W5_NPROC_FAIL getprocs errno=%d\n", v7_errno);
        return 1;
    }
    {
        unsigned int base = req.out[0];
        printf("W5_PROCS current=%u\n", base);
        memset(&req, 0, sizeof(req));
        req.op = W5_OP_SETRLIMIT;
        req.a0 = W5_RLIMIT_NPROC;
        req.a1 = base + 1;
        req.a2 = base + 1;
        if (v7_w5sys(&req) < 0) {
            printf("W5_NPROC_FAIL setrlimit errno=%d\n", v7_errno);
            return 1;
        }
    }
    pid = v7_fork();
    if (pid == 0) {
        v7_poll(0, 0, 3000);
        v7_exit(0);
    }
    if (pid < 0) {
        printf("W5_NPROC_FAIL first fork failed errno=%d\n", v7_errno);
        rc = 1;
    } else {
        pid2 = v7_fork();
        if (pid2 == 0)
            v7_exit(0);
        if (pid2 > 0) {
            v7_wait(&st);
            printf("W5_NPROC_FAIL second fork unexpectedly succeeded\n");
            rc = 1;
        } else {
            printf("W5_NPROC_OK first_fork=ok second_fork=EAGAIN\n");
        }
        v7_kill(pid, 15);
        v7_wait(&st);
    }
    memset(&req, 0, sizeof(req));
    req.op = W5_OP_SETRLIMIT;
    req.a0 = W5_RLIMIT_NPROC;
    req.a1 = 150;
    req.a2 = 150;
    v7_w5sys(&req);
    return rc;
}

static int test_audio(void)
{
    int fd = v7_open("/dev/pcaudio", V7_O_RDWR);
    struct pcaudio_state st;
    int rc = 0;

    if (fd < 0) {
        printf("W5_PCAUDIO_FAIL open errno=%d\n", v7_errno);
        return 1;
    }
    if (v7_ioctl(fd, PCAUDIO_IOCTL_SET_FREQ, (void *)880) < 0) {
        printf("W5_PCAUDIO_FAIL set_freq errno=%d\n", v7_errno);
        v7_close(fd);
        return 1;
    }
    v7_poll(0, 0, 120);
    memset(&st, 0, sizeof(st));
    v7_ioctl(fd, PCAUDIO_IOCTL_GET_STATE, &st);
    if (!st.active || st.freq_hz < 878 || st.freq_hz > 882 || st.divisor == 0) {
        printf("W5_PCAUDIO_FAIL state active=%u freq=%u\n", st.active, st.freq_hz);
        rc = 1;
    } else {
        printf("W5_PCAUDIO_OK freq=%u divisor=%u ticks=%u\n",
               st.freq_hz, st.divisor, st.ticks_played);
    }
    v7_ioctl(fd, PCAUDIO_IOCTL_STOP, 0);
    v7_ioctl(fd, PCAUDIO_IOCTL_GET_STATE, &st);
    if (st.active) {
        printf("W5_PCAUDIO_FAIL still active after stop\n");
        rc = 1;
    }
    v7_close(fd);
    return rc;
}

static int test_printer(void)
{
    struct lp_status st;
    int fd = v7_open("/dev/lp", V7_O_RDWR);
    const char *msg = "REUNIX_PARALLEL_PRINT_OK\n";
    int n;

    if (fd < 0) {
        printf("W5_LP_ABSENT (no parallel port backend)\n");
        return 0;
    }
    n = v7_write(fd, msg, (int)strlen(msg));
    memset(&st, 0, sizeof(st));
    if (v7_ioctl(fd, LP_IOCTL_STATUS, &st) < 0) {
        printf("W5_LP_FAIL status errno=%d\n", v7_errno);
        v7_close(fd);
        return 1;
    }
    v7_close(fd);
    if (n != (int)strlen(msg)) {
        printf("W5_LP_FAIL write n=%d errno=%d\n", n, v7_errno);
        return 1;
    }
    if (!st.present || st.bytes_written != (unsigned)strlen(msg)) {
        printf("W5_LP_FAIL present=%u bytes_written=%u\n", st.present, st.bytes_written);
        return 1;
    }
    printf("W5_LP_OK present=%u ready=%u bytes_written=%u\n",
           st.present, st.ready, st.bytes_written);
    return 0;
}

static int test_fsize(void)
{
    struct w5_req req;
    int fd;
    int n;
    int rc = 0;
    int err = 0;

    memset(&req, 0, sizeof(req));
    req.op = W5_OP_SETRLIMIT;
    req.a0 = W5_RLIMIT_FSIZE;
    req.a1 = 4;
    req.a2 = 0x7fffffffU;
    if (v7_w5sys(&req) < 0) {
        printf("W5_FSIZE_FAIL setrlimit errno=%d\n", v7_errno);
        return 1;
    }
    {
        unsigned int gc = 0;
        unsigned int gm = 0;
        memset(&req, 0, sizeof(req));
        req.op = W5_OP_GETRLIMIT;
        req.a0 = W5_RLIMIT_FSIZE;
        if (v7_w5sys(&req) == 0) {
            gc = req.out[0];
            gm = req.out[1];
            printf("W5_FSIZE_LIMIT cur=%u max=%u\n", gc, gm);
        }
    }
    fd = v7_creat("/etc/.w5probe_fsize", 0644);
    if (fd < 0) {
        printf("W5_FSIZE_FAIL creat errno=%d\n", v7_errno);
        return 1;
    }
    {
        struct v7_stat fst;
        memset(&fst, 0, sizeof(fst));
        v7_fstat(fd, &fst);
        (void)fst;
    }
    n = v7_write(fd, "12345678", 8);
    if (n != 4) {
        printf("W5_FSIZE_FAIL write1 n=%d expected=4\n", n);
        rc = 1;
    }
    {
        struct v7_stat fst;
        memset(&fst, 0, sizeof(fst));
        if (v7_fstat(fd, &fst) == 0 && fst.st_size != 4) {
            printf("W5_FSIZE_FAIL size=%d expected=4\n", (int)fst.st_size);
            rc = 1;
        }
    }
    if (v7_write(fd, "x", 1) < 0)
        err = v7_errno;
    v7_close(fd);
    v7_unlink("/etc/.w5probe_fsize");
    if (err != 27) {
        printf("W5_FSIZE_FAIL second write errno=%d expected=27\n", err);
        rc = 1;
    }
    if (rc == 0)
        printf("W5_FSIZE_OK limit=4 partial=4 second_errno=EFBIG\n");
    memset(&req, 0, sizeof(req));
    req.op = W5_OP_SETRLIMIT;
    req.a0 = W5_RLIMIT_FSIZE;
    req.a1 = 0;
    req.a2 = 0x7fffffffU;
    v7_w5sys(&req);
    return rc;
}

int main(void)
{
    int rc = 0;

    rc |= test_devinfo();
    rc |= test_nofile();
    rc |= test_nproc();
    rc |= test_fsize();
    rc |= test_audio();
    rc |= test_printer();
    printf(rc == 0 ? "W5PROBE_PASS\n" : "W5PROBE_FAIL\n");
    return rc;
}
