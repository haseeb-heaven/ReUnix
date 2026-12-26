/* ReUnix project code; not part of original Research Unix V7. */
/* /usr/bin/logger - send a log line to syslogd over the /dev/log socket. */
#include <stdio.h>
#include <string.h>
#include "v7_sys.h"

#define RUN_DIR "/var/run"

static void ensure_run_dir(void)
{
    struct v7_stat st;

    if (v7_stat("/var", &st) < 0)
        v7_mknod("/var", 040755, 0);
    if (v7_stat(RUN_DIR, &st) < 0)
        v7_mknod(RUN_DIR, 040755, 0);
}

static int build_message(int argc, char **argv, char *buf, int cap)
{
    const char *tag = "logger";
    int i = 1;
    int len;

    if (i < argc && strcmp(argv[i], "-t") == 0 && i + 1 < argc) {
        tag = argv[i + 1];
        i += 2;
    }
    if (i >= argc)
        return -1;
    len = snprintf(buf, (size_t)cap, "%s: ", tag);
    for (; i < argc; i++) {
        int l = (int)strlen(argv[i]);
        if (len + l + 2 >= cap)
            break;
        memcpy(buf + len, argv[i], (size_t)l);
        len += l;
        if (i + 1 < argc)
            buf[len++] = ' ';
    }
    buf[len] = '\0';
    return len;
}

int main(int argc, char **argv)
{
    char buf[400];
    char client[40];
    int len;
    int sock;
    struct v7_sock_req req;

    len = build_message(argc, argv, buf, (int)sizeof(buf));
    if (len < 0) {
        printf("usage: logger [-t tag] message...\n");
        return 1;
    }
    memset(&req, 0, sizeof(req));
    req.op = V7_SOCKOP_SOCKET;
    req.a0 = V7_AF_UNIX;
    req.a1 = V7_SOCK_DGRAM;
    sock = v7_socketcall(&req);
    if (sock < 0) {
        printf("LOGGER_FAIL socket errno=%d\n", v7_errno);
        return 1;
    }
    ensure_run_dir();
    snprintf(client, sizeof(client), RUN_DIR "/.log.%d", v7_getpid());
    v7_unlink(client);
    memset(&req, 0, sizeof(req));
    req.op = V7_SOCKOP_BIND;
    req.a0 = sock;
    snprintf(req.path, sizeof(req.path), "%s", client);
    if (v7_socketcall(&req) < 0) {
        printf("LOGGER_FAIL bind errno=%d\n", v7_errno);
        v7_close(sock);
        return 1;
    }
    memset(&req, 0, sizeof(req));
    req.op = V7_SOCKOP_SENDTO;
    req.a0 = sock;
    req.a1 = len;
    req.buf = buf;
    snprintf(req.path, sizeof(req.path), "/dev/log");
    if (v7_socketcall(&req) != len) {
        printf("LOGGER_FAIL sendto errno=%d\n", v7_errno);
        v7_close(sock);
        v7_unlink(client);
        return 1;
    }
    v7_close(sock);
    v7_unlink(client);
    printf("LOGGER_SENT bytes=%d\n", len);
    return 0;
}
