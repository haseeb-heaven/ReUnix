/* ReUnix project code; not part of original Research Unix V7. */
#include <stdio.h>
#include <string.h>
#include <arpa/inet.h>
#include "v7_sys.h"

int main(int argc, char **argv)
{
    struct v7_sock_req req;
    struct v7_netconf c;
    int set = (argc >= 2);
    int r;

    memset(&req, 0, sizeof(req));
    memset(&c, 0, sizeof(c));
    req.op = V7_SOCKOP_NETCONF;
    req.a0 = set ? 1 : 0;
    req.a1 = (int)sizeof(c);
    req.buf = &c;
    if (set) {
        if (argc < 4) {
            printf("usage: ifconfig [ip mask gateway]\n");
            return 1;
        }
        {
            uint32_t v = ntohl(inet_addr(argv[1]));
            c.ip[0] = (unsigned char)(v >> 24); c.ip[1] = (unsigned char)(v >> 16);
            c.ip[2] = (unsigned char)(v >> 8); c.ip[3] = (unsigned char)v;
            v = ntohl(inet_addr(argv[2]));
            c.mask[0] = (unsigned char)(v >> 24); c.mask[1] = (unsigned char)(v >> 16);
            c.mask[2] = (unsigned char)(v >> 8); c.mask[3] = (unsigned char)v;
            v = ntohl(inet_addr(argv[3]));
            c.gw[0] = (unsigned char)(v >> 24); c.gw[1] = (unsigned char)(v >> 16);
            c.gw[2] = (unsigned char)(v >> 8); c.gw[3] = (unsigned char)v;
        }
    }
    r = v7_socketcall(&req);
    if (r < 0) {
        printf("ifconfig: error %d\n", v7_errno);
        return 1;
    }
    printf("ne0: flags=%s\n", c.up ? "UP" : "DOWN");
    printf("    inet %u.%u.%u.%u netmask %u.%u.%u.%u gateway %u.%u.%u.%u\n",
        c.ip[0], c.ip[1], c.ip[2], c.ip[3],
        c.mask[0], c.mask[1], c.mask[2], c.mask[3],
        c.gw[0], c.gw[1], c.gw[2], c.gw[3]);
    printf("    ether %02x:%02x:%02x:%02x:%02x:%02x\n",
        c.mac[0], c.mac[1], c.mac[2], c.mac[3], c.mac[4], c.mac[5]);
    printf("REUNIX_IFCONFIG_OK\n");
    if (set)
        printf("REUNIX_IFCONFIG_SET_OK\n");
    return 0;
}
