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

static void read_printcap(char *dev, int devmax)
{
    int fd = v7_open("/etc/printcap", V7_O_RDONLY);
    char buf[128];
    int n;

    if (fd < 0)
        return;
    n = v7_read(fd, buf, sizeof(buf) - 1);
    v7_close(fd);
    if (n <= 0)
        return;
    buf[n] = '\0';
    {
        char *p = buf;
        while (*p) {
            char *eol = p;
            while (*eol && *eol != '\n')
                eol++;
            if (strncmp(p, "lp=", 3) == 0) {
                int len = (int)(eol - (p + 3));
                if (len > devmax - 1)
                    len = devmax - 1;
                memcpy(dev, p + 3, (size_t)len);
                dev[len] = '\0';
                return;
            }
            p = *eol ? eol + 1 : eol;
        }
    }
}

static void log_line(const char *line)
{
    int fd = v7_open("/var/log/lpd.log", V7_O_WRONLY);
    struct v7_stat st;

    if (v7_stat("/var/log", &st) < 0)
        return;
    if (fd < 0)
        fd = v7_creat("/var/log/lpd.log", 0666);
    if (fd >= 0) {
        v7_write(fd, line, (int)strlen(line));
        v7_write(fd, "\n", 1);
        v7_close(fd);
    }
}

int main(int argc, char **argv)
{
    char device[32];
    int cycles = -1;
    int i;
    int printed = 0;

    snprintf(device, sizeof(device), "/dev/lp");
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-n") == 0 && i + 1 < argc)
            cycles = atoi(argv[++i]);
        else if (strcmp(argv[i], "-d") == 0 && i + 1 < argc) {
            snprintf(device, sizeof(device), "%s", argv[++i]);
        }
    }
    read_printcap(device, (int)sizeof(device));
    printf("LPD_STARTED device=%s\n", device);
    v7_poll(0, 0, 50);

    for (i = 0; cycles < 0 || i < cycles; i++) {
        int dfd = v7_open(SPOOL_DIR, V7_O_RDONLY);
        struct v7_direct de;
        int n;
        int found = 0;

        if (dfd >= 0) {
            while ((n = v7_read(dfd, &de, sizeof(de))) == (int)sizeof(de)) {
                char name[15];
                char path[64];
                struct v7_stat st;
                int in, out;
                char buf[512];
                int r;
                int total = 0;
                int failed = 0;

                if (de.d_ino == 0)
                    continue;
                memcpy(name, de.d_name, 14);
                name[14] = '\0';
                if (strncmp(name, "df", 2) != 0)
                    continue;
                found = 1;
                snprintf(path, sizeof(path), "%s/%s", SPOOL_DIR, name);
                if (v7_stat(path, &st) < 0)
                    break;
                in = v7_open(path, V7_O_RDONLY);
                if (in < 0)
                    break;
                out = v7_open(device, V7_O_WRONLY);
                if (out < 0) {
                    printf("LPD_NO_PRINTER device=%s errno=%d\n", device, v7_errno);
                    v7_close(in);
                    v7_close(dfd);
                    return 1;
                }
                while ((r = v7_read(in, buf, sizeof(buf))) > 0) {
                    int off = 0;
                    while (off < r) {
                        int w = v7_write(out, buf + off, r - off);
                        if (w <= 0) {
                            failed = 1;
                            break;
                        }
                        off += w;
                        total += w;
                    }
                    if (failed)
                        break;
                }
                v7_close(out);
                v7_close(in);
                if (failed) {
                    printf("LPD_FAILED job=%s errno=%d\n", name, v7_errno);
                    v7_close(dfd);
                    return 1;
                }
                v7_unlink(path);
                printed++;
                printf("LPD_PRINTED job=%s bytes=%d device=%s\n", name, total, device);
                {
                    char line[96];
                    snprintf(line, sizeof(line), "printed %s bytes=%d device=%s", name, total, device);
                    log_line(line);
                }
                break;
            }
            v7_close(dfd);
        }
        (void)found;
        v7_poll(0, 0, 100);
    }
    printf("LPD_EXIT printed=%d\n", printed);
    return 0;
}
