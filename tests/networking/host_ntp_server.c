/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Host-side SNTP responder for the W5 time-sync QEMU test.
 * Answers NTP mode-3 requests on 0.0.0.0:<port> with a fixed transmit
 * timestamp (<unix-epoch>) so the guest's ntpdate result is deterministic.
 */
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define NTP_EPOCH_DELTA 2208988800UL

static void put_be32(unsigned char *p, unsigned int v)
{
    p[0] = (unsigned char)(v >> 24);
    p[1] = (unsigned char)(v >> 16);
    p[2] = (unsigned char)(v >> 8);
    p[3] = (unsigned char)v;
}

int main(int argc, char **argv)
{
    struct sockaddr_in sa;
    struct sockaddr_in from;
    socklen_t flen;
    unsigned char req[64];
    unsigned char rep[48];
    unsigned int fixed = 0;
    int port = 123;
    int fd;

    if (argc >= 3) {
        port = atoi(argv[1]);
        fixed = (unsigned int)strtoul(argv[2], NULL, 10);
    } else {
        fprintf(stderr, "usage: host_ntp_server <port> <unix-epoch>\n");
        return 2;
    }
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        perror("socket");
        return 1;
    }
    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_port = htons((uint16_t)port);
    sa.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(fd, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
        perror("bind");
        return 1;
    }
    printf("HOST_NTP_READY port=%d epoch=%u\n", port, fixed);
    fflush(stdout);
    for (int i = 0; i < 8; i++) {
        int n;
        flen = sizeof(from);
        n = (int)recvfrom(fd, req, sizeof(req), 0, (struct sockaddr *)&from, &flen);
        if (n < 48)
            continue;
        if ((req[0] & 7) != 3)
            continue;
        memset(rep, 0, sizeof(rep));
        rep[0] = 0x24; /* LI=0, VN=4, mode=4 (server) */
        rep[1] = 1;    /* stratum 1 */
        put_be32(rep + 40, fixed + (unsigned int)NTP_EPOCH_DELTA);
        put_be32(rep + 44, 0x80000000U);
        if (sendto(fd, rep, sizeof(rep), 0, (struct sockaddr *)&from, flen) > 0) {
            printf("HOST_NTP_REPLIED epoch=%u\n", fixed);
            fflush(stdout);
        }
    }
    close(fd);
    return 0;
}
