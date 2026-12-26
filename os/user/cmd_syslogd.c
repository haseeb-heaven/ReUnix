/* ReUnix project code; not part of original Research Unix V7. */
/*
 * /usr/bin/syslogd - system log daemon. Receives messages on the AF_UNIX
 * datagram socket /dev/log, timestamps them with the kernel UTC clock, and
 * appends them to /var/log/messages with size-based rotation.
 *   syslogd [-n messages] [-p socket_path] [-f log_file]
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "v7_sys.h"

#define MSG_MAX 480

static void ensure_dir(const char *dir)
{
    struct v7_stat st;

    if (v7_stat(dir, &st) < 0)
        v7_mknod(dir, 040755, 0);
}

static int append_line(const char *path, const char *text)
{
    struct v7_stat st;
    int fd;
    char line[MSG_MAX + 32];
    int n;

    if (v7_stat(path, &st) == 0 && st.st_size > 32768) {
        char rot[64];
        snprintf(rot, sizeof(rot), "%s.1", path);
        v7_unlink(rot);
        v7_link(path, rot);
        v7_unlink(path);
    }
    fd = v7_open(path, V7_O_WRONLY);
    if (fd < 0)
        fd = v7_creat(path, 0644);
    if (fd < 0)
        return -1;
    v7_lseek(fd, 0, 2);
    n = snprintf(line, sizeof(line), "%d %s\n", (int)v7_time(0), text);
    v7_write(fd, line, n);
    v7_close(fd);
    return 0;
}

int main(int argc, char **argv)
{
    const char *sock_path = "/dev/log";
    const char *log_path = "/var/log/messages";
    int max_msgs = -1;
    int count = 0;
    int sock;
    struct v7_sock_req req;
    char buf[MSG_MAX + 1];

    {
        int i = 1;
        while (i < argc) {
            if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) {
                max_msgs = atoi(argv[i + 1]);
                i += 2;
            } else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
                sock_path = argv[i + 1];
                i += 2;
            } else if (strcmp(argv[i], "-f") == 0 && i + 1 < argc) {
                log_path = argv[i + 1];
                i += 2;
            } else {
                i++;
            }
        }
    }
    ensure_dir("/var");
    ensure_dir("/var/log");
    ensure_dir("/dev");

    memset(&req, 0, sizeof(req));
    req.op = V7_SOCKOP_SOCKET;
    req.a0 = V7_AF_UNIX;
    req.a1 = V7_SOCK_DGRAM;
    sock = v7_socketcall(&req);
    if (sock < 0) {
        printf("SYSLOGD_FAIL socket errno=%d\n", v7_errno);
        return 1;
    }
    v7_unlink(sock_path);
    memset(&req, 0, sizeof(req));
    req.op = V7_SOCKOP_BIND;
    req.a0 = sock;
    snprintf(req.path, sizeof(req.path), "%s", sock_path);
    if (v7_socketcall(&req) < 0) {
        printf("SYSLOGD_FAIL bind %s errno=%d\n", sock_path, v7_errno);
        return 1;
    }
    append_line(log_path, "syslogd started");
    printf("SYSLOGD_READY path=%s log=%s\n", sock_path, log_path);

    while (max_msgs < 0 || count < max_msgs) {
        int n;

        memset(&req, 0, sizeof(req));
        req.op = V7_SOCKOP_RECVFROM;
        req.a0 = sock;
        req.a1 = MSG_MAX;
        req.buf = buf;
        n = v7_socketcall(&req);
        if (n <= 0) {
            printf("SYSLOGD_RECV_ERR errno=%d\n", v7_errno);
            break;
        }
        buf[n] = '\0';
        while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r'))
            buf[--n] = '\0';
        append_line(log_path, buf);
        printf("SYSLOGD_MSG %s\n", buf);
        count++;
    }
    v7_close(sock);
    v7_unlink(sock_path);
    printf("SYSLOGD_EXIT count=%d\n", count);
    return 0;
}
