/* ReUnix project code; not part of original Research Unix V7. */
/*
 * /usr/bin/lpr - enqueue a file (or stdin) into the V7-style line printer
 * spool directory /usr/spool/lpd for /usr/bin/lpd to print.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "v7_sys.h"

#define SPOOL_DIR "/usr/spool/lpd"
#define SEQ_FILE "/usr/spool/lpd/.seq"

static void ensure_spool(void)
{
    struct v7_stat st;

    if (v7_stat(SPOOL_DIR, &st) < 0)
        v7_mknod(SPOOL_DIR, 040777, 0);
}

static int read_seq(void)
{
    int fd = v7_open(SEQ_FILE, V7_O_RDONLY);
    char buf[16];
    int n;
    int v = 0;

    if (fd < 0)
        return 0;
    n = v7_read(fd, buf, sizeof(buf) - 1);
    v7_close(fd);
    if (n <= 0)
        return 0;
    buf[n] = '\0';
    v = atoi(buf);
    if (v < 0 || v > 9998)
        v = 0;
    return v;
}

static void write_seq(int v)
{
    char buf[16];
    int fd;
    int n = snprintf(buf, sizeof(buf), "%d\n", v);

    fd = v7_creat(SEQ_FILE, 0666);
    if (fd >= 0) {
        v7_write(fd, buf, n);
        v7_close(fd);
    }
}

int main(int argc, char **argv)
{
    int in = 0;
    char job[24];
    char path[48];
    int seq;
    int out;
    int total = 0;
    char buf[512];
    int n;

    ensure_spool();
    seq = read_seq() + 1;
    snprintf(job, sizeof(job), "dfA%04d", seq);
    snprintf(path, sizeof(path), "%s/%s", SPOOL_DIR, job);

    if (argc > 1) {
        in = v7_open(argv[1], V7_O_RDONLY);
        if (in < 0) {
            printf("lpr: cannot open %s (errno %d)\n", argv[1], v7_errno);
            return 1;
        }
    }
    out = v7_creat(path, 0666);
    if (out < 0) {
        printf("lpr: cannot create spool file (errno %d)\n", v7_errno);
        if (argc > 1)
            v7_close(in);
        return 1;
    }
    while ((n = v7_read(in, buf, sizeof(buf))) > 0) {
        int off = 0;
        while (off < n) {
            int w = v7_write(out, buf + off, n - off);
            if (w <= 0)
                break;
            off += w;
            total += w;
        }
    }
    v7_close(out);
    if (argc > 1)
        v7_close(in);
    write_seq(seq);
    printf("LP_QUEUED job=%s bytes=%d file=%s\n", job, total, path);
    return 0;
}
