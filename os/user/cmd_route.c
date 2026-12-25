/* ReUnix project code; not part of original Research Unix V7. */
#include <stdio.h>
#include <string.h>
#include <arpa/inet.h>
#include "v7_sys.h"

int main(int argc, char **argv)
{
    struct v7_sock_req req;
    struct v7_routeentry ent;
    struct v7_routeentry arr[8];
    int n, i;

    if (argc >= 5 && strcmp(argv[1], "add") == 0) {
        uint32_t v;
        int j;

        memset(&ent, 0, sizeof(ent));
        v = ntohl(inet_addr(argv[2]));
        for (j = 0; j < 4; j++)
            ent.dst[j] = (unsigned char)(v >> (24 - 8 * j));
        v = ntohl(inet_addr(argv[3]));
        for (j = 0; j < 4; j++)
            ent.mask[j] = (unsigned char)(v >> (24 - 8 * j));
        v = ntohl(inet_addr(argv[4]));
        for (j = 0; j < 4; j++)
            ent.gw[j] = (unsigned char)(v >> (24 - 8 * j));
        ent.valid = 1;
        memset(&req, 0, sizeof(req));
        req.op = V7_SOCKOP_NETROUTE;
        req.a0 = 1;
        req.a1 = (int)sizeof(ent);
        req.buf = &ent;
        if (v7_socketcall(&req) < 0) {
            printf("route: error %d\n", v7_errno);
            return 1;
        }
        printf("route added\n");
        return 0;
    }
    memset(&req, 0, sizeof(req));
    memset(arr, 0, sizeof(arr));
    req.op = V7_SOCKOP_NETROUTE;
    req.a0 = 0;
    req.a1 = (int)sizeof(arr);
    req.buf = arr;
    n = v7_socketcall(&req);
    if (n < 0) {
        printf("route: error %d\n", v7_errno);
        return 1;
    }
    for (i = 0; i < n; i++) {
        printf("%u.%u.%u.%u mask %u.%u.%u.%u via %u.%u.%u.%u\n",
            arr[i].dst[0], arr[i].dst[1], arr[i].dst[2], arr[i].dst[3],
            arr[i].mask[0], arr[i].mask[1], arr[i].mask[2], arr[i].mask[3],
            arr[i].gw[0], arr[i].gw[1], arr[i].gw[2], arr[i].gw[3]);
    }
    printf("REUNIX_ROUTE_OK\n");
    return 0;
}
