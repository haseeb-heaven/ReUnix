/* ReUnix project code; not part of original Research Unix V7.
 * Tiny QEMU human-monitor client used by the QEMU verification scripts:
 * sends one command to the telnet monitor port and prints the response. */

#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    int port;
    int fd;
    struct sockaddr_in addr;
    char cmd[512];
    char buf[1024];
    size_t len = 0;
    int waited = 0;

    if (argc < 3) {
        fprintf(stderr, "usage: %s <monitor-port> <command...>\n", argv[0]);
        return 2;
    }
    port = atoi(argv[1]);
    for (int i = 2; i < argc; i++) {
        size_t n = strlen(argv[i]);
        if (len + n + 2 >= sizeof(cmd))
            break;
        if (len > 0)
            cmd[len++] = ' ';
        memcpy(cmd + len, argv[i], n);
        len += n;
    }
    cmd[len++] = '\n';
    cmd[len] = '\0';

    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        fprintf(stderr, "v7mon: socket failed\n");
        return 1;
    }
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((uint16_t)port);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(fd);
        fprintf(stderr, "v7mon: connect to monitor port %d failed\n", port);
        return 1;
    }
    {
        struct pollfd pfd;
        pfd.fd = fd;
        pfd.events = POLLIN;
        pfd.revents = 0;
        if (poll(&pfd, 1, 1000) > 0)
            (void)recv(fd, buf, sizeof(buf), 0);
    }
    if (send(fd, cmd, len, 0) < 0) {
        close(fd);
        fprintf(stderr, "v7mon: send failed\n");
        return 1;
    }
    {
        int done = 0;
        while (!done && waited < 3000) {
            struct pollfd pfd;
            ssize_t n;
            pfd.fd = fd;
            pfd.events = POLLIN;
            pfd.revents = 0;
            if (poll(&pfd, 1, 200) <= 0) {
                waited += 200;
                continue;
            }
            n = recv(fd, buf, sizeof(buf) - 1U, 0);
            if (n <= 0) {
                done = 1;
            } else {
                buf[n] = '\0';
                fputs(buf, stdout);
                waited += 50;
                if (strstr(buf, "screendump") != NULL)
                    done = 1;
            }
        }
    }
    close(fd);
    return 0;
}
