/* ReUnix project code; not part of original Research Unix V7. */
/*
 * /usr/bin/ntpdate - SNTP (RFC 4330) client over UDP. Queries an NTP server
 * and sets the kernel UTC clock with stime().
 *   ntpdate [-p port] [-q] <server-ip>
 * -q only reports the offset without changing the clock.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "v7_sys.h"

#define NTP_EPOCH_DELTA 2208988800UL

static unsigned int be32(const unsigned char *p)
{
    return ((unsigned int)p[0] << 24) | ((unsigned int)p[1] << 16) |
           ((unsigned int)p[2] << 8) | (unsigned int)p[3];
}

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
    socklen_t flen = sizeof(from);
    struct v7_pollfd pfd;
    unsigned char pkt[48];
    int port = 123;
    int query_only = 0;
    const char *server = NULL;
    int fd;
    int n;
    int r;
    unsigned int secs;
    unsigned int frac;
    long ntp_unix;
    long now;
    long offset;

    {
        int i = 1;
        while (i < argc) {
            if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
                port = atoi(argv[i + 1]);
                i += 2;
            } else if (strcmp(argv[i], "-q") == 0) {
                query_only = 1;
                i++;
            } else {
                server = argv[i];
                i++;
            }
        }
    }
    if (server == NULL) {
        printf("usage: ntpdate [-p port] [-q] <server-ip>\n");
        return 1;
    }
    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_port = htons((uint16_t)port);
    sa.sin_addr.s_addr = inet_addr(server);
    if (sa.sin_addr.s_addr == (uint32_t)-1) {
        printf("NTPDATE_FAIL bad server address %s\n", server);
        return 1;
    }
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        printf("NTPDATE_FAIL socket errno=%d\n", errno);
        return 1;
    }
    memset(pkt, 0, sizeof(pkt));
    pkt[0] = 0x1b; /* LI=0, VN=3, mode=3 (client) */
    put_be32(pkt + 40, (unsigned int)(time(NULL) + (long)NTP_EPOCH_DELTA));
    if (sendto(fd, pkt, sizeof(pkt), 0, (const struct sockaddr *)&sa, sizeof(sa)) != (int)sizeof(pkt)) {
        printf("NTPDATE_FAIL sendto errno=%d\n", errno);
        close(fd);
        return 1;
    }
    pfd.fd = fd;
    pfd.events = V7_POLLIN;
    pfd.revents = 0;
    r = v7_poll(&pfd, 1, 3000);
    if (r <= 0) {
        printf("NTPDATE_FAIL timeout r=%d\n", r);
        close(fd);
        return 1;
    }
    n = recvfrom(fd, pkt, sizeof(pkt), 0, (struct sockaddr *)&from, &flen);
    close(fd);
    if (n < 48) {
        printf("NTPDATE_FAIL short reply n=%d\n", n);
        return 1;
    }
    if ((pkt[0] & 7) != 4 && (pkt[0] & 7) != 5) {
        printf("NTPDATE_FAIL mode=%u\n", (unsigned)(pkt[0] & 7));
        return 1;
    }
    secs = be32(pkt + 40);
    frac = be32(pkt + 44);
    if (secs < NTP_EPOCH_DELTA) {
        printf("NTPDATE_FAIL invalid transmit timestamp %u\n", secs);
        return 1;
    }
    ntp_unix = (long)(secs - NTP_EPOCH_DELTA);
    now = (long)time(NULL);
    offset = ntp_unix - now;
    printf("NTPDATE_REPLY server=%s unix=%ld frac=%u local=%ld offset=%ld\n",
           server, ntp_unix, frac, now, offset);
    if (query_only) {
        printf("NTPDATE_OK query_only=1\n");
        return 0;
    }
    if (v7_stime((int32_t)ntp_unix) < 0) {
        printf("NTPDATE_FAIL stime errno=%d\n", v7_errno);
        return 1;
    }
    now = (long)time(NULL);
    if (now < ntp_unix - 1 || now > ntp_unix + 1) {
        printf("NTPDATE_FAIL clock not set now=%ld\n", now);
        return 1;
    }
    printf("NTPDATE_OK server=%s unix=%ld offset=%ld\n", server, ntp_unix, offset);
    return 0;
}
