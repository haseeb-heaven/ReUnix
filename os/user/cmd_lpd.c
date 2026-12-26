/* ReUnix project code; not part of original Research Unix V7. */
/*
 * /usr/bin/lpd - line printer spool daemon. Scans /usr/spool/lpd for df*
 * jobs, sends each file to the parallel printer device (/dev/lp by default,
 * or the lp= entry of /etc/printcap), then removes the spool file.
 *   lpd [-n cycles] [-d device]
 * With -n N it exits after N scan cycles (used by the QEMU test); without it
 * the daemon runs forever.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "v7_sys.h"

#define SPOOL_DIR "/usr/spool/lpd"

static int copy_span(char *dst, int cap, const char *src, int len)
{
    if (len < 0)
        len = 0;
    if (len >= cap)
        len = cap - 1;
    for (int i = 0; i < len; i++)
        dst[i] = src[i];
    dst[len] = '\0';
    return len;
}

static void read_printcap(char *dev, int devmax)
{
    int fd = v7_open("/etc/printcap", V7_O_RDONLY);
    char buf[128];
    int n;

    if (fd < 0)
        return;
    n = v7_read(fd, buf, (int)sizeof(buf) - 1);
    v7_close(fd);
    if (n <= 0)
        return;
    buf[n] = '\0';
    {
        const char *p = buf;
        while (*p) {
            const char *eol = p;
            while (*eol && *eol != '\n')
                eol++;
            if (strncmp(p, "lp=", 3) == 0) {
                copy_span(dev, devmax, p + 3, (int)(eol - (p + 3)));
                return;
            }
            p = *eol ? eol + 1 : eol;
        }
    }
}

static void log_line(const char *line)
{
    struct v7_stat st;
    int fd;

    if (v7_stat("/var/log", &st) < 0)
        return;
    fd = v7_open("/var/log/lpd.log", V7_O_WRONLY);
    if (fd < 0)
        fd = v7_creat("/var/log/lpd.log", 0666);
    if (fd >= 0) {
        v7_write(fd, line, (int)strlen(line));
        v7_write(fd, "\n", 1);
        v7_close(fd);
    }
}

static int read_dir_record(int fd, struct v7_direct *de)
{
    int n = v7_read(fd, de, (int)sizeof(*de));
    return n == (int)sizeof(*de);
}

static int spool_name(const struct v7_direct *de, char *name, int cap)
{
    int i = 0;

    while (i + 1 < cap && i < 14 && de->d_name[i] != '\0') {
        name[i] = de->d_name[i];
        i++;
    }
    name[i] = '\0';
    return strncmp(name, "df", 2) == 0;
}

static int find_next_job(char *name, int cap)
{
    int dfd = v7_open(SPOOL_DIR, V7_O_RDONLY);
    struct v7_direct de;
    int found = 0;

    if (dfd < 0)
        return 0;
    while (read_dir_record(dfd, &de)) {
        if (de.d_ino != 0 && spool_name(&de, name, cap)) {
            found = 1;
            break;
        }
    }
    v7_close(dfd);
    return found;
}

static int send_file(int in, int out)
{
    char buf[512];
    int r;

    while ((r = v7_read(in, buf, (int)sizeof(buf))) > 0) {
        int off = 0;
        while (off < r) {
            int w = v7_write(out, buf + off, r - off);
            if (w <= 0)
                return -1;
            off += w;
        }
    }
    return r < 0 ? -1 : 0;
}

static int print_job(const char *device, const char *name)
{
    char path[64];
    struct v7_stat st;
    int total;
    int in;
    int out;

    snprintf(path, sizeof(path), "%s/%s", SPOOL_DIR, name);
    if (v7_stat(path, &st) < 0)
        return -2;
    total = (int)st.st_size;
    in = v7_open(path, V7_O_RDONLY);
    if (in < 0)
        return -2;
    out = v7_open(device, V7_O_WRONLY);
    if (out < 0) {
        printf("LPD_NO_PRINTER device=%s errno=%d\n", device, v7_errno);
        v7_close(in);
        return -1;
    }
    if (send_file(in, out) < 0) {
        printf("LPD_FAILED job=%s errno=%d\n", name, v7_errno);
        v7_close(out);
        v7_close(in);
        return -1;
    }
    v7_close(out);
    v7_close(in);
    v7_unlink(path);
    printf("LPD_PRINTED job=%s bytes=%d device=%s\n", name, total, device);
    {
        char line[96];
        snprintf(line, sizeof(line), "printed %s bytes=%d device=%s", name, total, device);
        log_line(line);
    }
    return 0;
}

int main(int argc, char **argv)
{
    char device[32];
    int cycles = -1;
    int printed = 0;

    snprintf(device, sizeof(device), "/dev/lp");
    {
        int i = 1;
        while (i < argc) {
            if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) {
                cycles = atoi(argv[i + 1]);
                i += 2;
            } else if (strcmp(argv[i], "-d") == 0 && i + 1 < argc) {
                snprintf(device, sizeof(device), "%s", argv[i + 1]);
                i += 2;
            } else {
                i++;
            }
        }
    }
    read_printcap(device, (int)sizeof(device));
    printf("LPD_STARTED device=%s\n", device);
    v7_poll(0, 0, 50);

    for (int cycle = 0; cycles < 0 || cycle < cycles; cycle++) {
        char name[15];
        int rc;

        if (!find_next_job(name, (int)sizeof(name))) {
            v7_poll(0, 0, 100);
            continue;
        }
        rc = print_job(device, name);
        if (rc == -1)
            return 1;
        if (rc == 0)
            printed++;
        v7_poll(0, 0, 100);
    }
    printf("LPD_EXIT printed=%d\n", printed);
    return 0;
}
