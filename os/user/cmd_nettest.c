/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Small TCP/UDP client and server used by the QEMU networking tests.
 * Modes:
 *   tcpserver <ip> <port>   accept one connection, expect PING, reply PONG
 *   tcpclient <ip> <port>   connect, send PING, expect PONG
 *   udpserver <ip> <port>   receive one datagram, reply PONG
 *   udpclient <ip> <port>   send PING, expect PONG
 */
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

static void fill_addr(struct sockaddr_in *sa, const char *ip, int port)
{
    memset(sa, 0, sizeof(*sa));
    sa->sin_family = AF_INET;
    sa->sin_port = htons((uint16_t)port);
    sa->sin_addr.s_addr = inet_addr(ip);
}

static int tcp_server(const char *ip, int port)
{
    struct sockaddr_in sa;
    int sfd, cfd, n;
    char buf[64];

    fill_addr(&sa, ip, port);
    sfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sfd < 0) {
        printf("nettest: socket failed %d\n", errno);
        return 1;
    }
    if (bind(sfd, (const struct sockaddr *)&sa, sizeof(sa)) < 0) {
        printf("nettest: bind failed %d\n", errno);
        return 1;
    }
    if (listen(sfd, 4) < 0) {
        printf("nettest: listen failed %d\n", errno);
        return 1;
    }
    printf("nettest: tcp server listening on %s:%d\n", ip, port);
    cfd = accept(sfd, NULL, NULL);
    if (cfd < 0) {
        printf("nettest: accept failed %d\n", errno);
        return 1;
    }
    printf("nettest: tcp accepted\n");
    n = recv(cfd, buf, sizeof(buf) - 1, 0);
    if (n <= 0) {
        printf("nettest: recv failed n=%d errno=%d\n", n, errno);
        return 1;
    }
    buf[n] = '\0';
    printf("nettest: tcp received '%s'\n", buf);
    if (send(cfd, "PONG", 4, 0) != 4) {
        printf("nettest: send failed %d\n", errno);
        return 1;
    }
    close(cfd);
    close(sfd);
    printf("REUNIX_NETTEST_TCP_SERVER_OK\n");
    return 0;
}

static int tcp_client(const char *ip, int port)
{
    struct sockaddr_in sa;
    int fd, n;
    char buf[64];

    fill_addr(&sa, ip, port);
    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        printf("nettest: socket failed %d\n", errno);
        return 1;
    }
    if (connect(fd, (const struct sockaddr *)&sa, sizeof(sa)) < 0) {
        printf("nettest: connect failed %d\n", errno);
        return 1;
    }
    printf("nettest: connected to %s:%d\n", ip, port);
    if (send(fd, "PING", 4, 0) != 4) {
        printf("nettest: send failed %d\n", errno);
        return 1;
    }
    n = recv(fd, buf, sizeof(buf) - 1, 0);
    if (n <= 0) {
        printf("nettest: recv failed n=%d errno=%d\n", n, errno);
        return 1;
    }
    buf[n] = '\0';
    printf("nettest: tcp received '%s'\n", buf);
    close(fd);
    if (strcmp(buf, "PONG") != 0)
        return 1;
    printf("REUNIX_NETTEST_TCP_CLIENT_OK\n");
    return 0;
}

static int udp_server(const char *ip, int port)
{
    struct sockaddr_in sa;
    struct sockaddr_in from;
    socklen_t flen = sizeof(from);
    int fd, n;
    char buf[64];

    fill_addr(&sa, ip, port);
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        printf("nettest: socket failed %d\n", errno);
        return 1;
    }
    if (bind(fd, (const struct sockaddr *)&sa, sizeof(sa)) < 0) {
        printf("nettest: bind failed %d\n", errno);
        return 1;
    }
    printf("nettest: udp server listening on %s:%d\n", ip, port);
    n = recvfrom(fd, buf, sizeof(buf) - 1, 0, (struct sockaddr *)&from, &flen);
    if (n <= 0) {
        printf("nettest: recvfrom failed n=%d errno=%d\n", n, errno);
        return 1;
    }
    buf[n] = '\0';
    printf("nettest: udp received '%s'\n", buf);
    if (sendto(fd, "PONG", 4, 0, (const struct sockaddr *)&from, flen) != 4) {
        printf("nettest: sendto failed %d\n", errno);
        return 1;
    }
    close(fd);
    printf("REUNIX_NETTEST_UDP_SERVER_OK\n");
    return 0;
}

static int udp_client(const char *ip, int port)
{
    struct sockaddr_in sa;
    char buf[64];
    int fd, n;

    fill_addr(&sa, ip, port);
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        printf("nettest: socket failed %d\n", errno);
        return 1;
    }
    if (sendto(fd, "PING", 4, 0, (const struct sockaddr *)&sa, sizeof(sa)) != 4) {
        printf("nettest: sendto failed %d\n", errno);
        return 1;
    }
    n = recvfrom(fd, buf, sizeof(buf) - 1, 0, NULL, NULL);
    if (n <= 0) {
        printf("nettest: recvfrom failed n=%d errno=%d\n", n, errno);
        return 1;
    }
    buf[n] = '\0';
    printf("nettest: udp received '%s'\n", buf);
    close(fd);
    if (strcmp(buf, "PONG") != 0)
        return 1;
    printf("REUNIX_NETTEST_UDP_CLIENT_OK\n");
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 4) {
        printf("usage: nettest tcpserver|tcpclient|udpserver|udpclient <ip> <port>\n");
        return 1;
    }
    if (strcmp(argv[1], "tcpserver") == 0)
        return tcp_server(argv[2], atoi(argv[3]));
    if (strcmp(argv[1], "tcpclient") == 0)
        return tcp_client(argv[2], atoi(argv[3]));
    if (strcmp(argv[1], "udpserver") == 0)
        return udp_server(argv[2], atoi(argv[3]));
    if (strcmp(argv[1], "udpclient") == 0)
        return udp_client(argv[2], atoi(argv[3]));
    printf("nettest: unknown mode\n");
    return 1;
}
