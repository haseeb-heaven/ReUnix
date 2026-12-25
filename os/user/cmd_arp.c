/* ReUnix project code; not part of original Research Unix V7. */
#include <stdio.h>
#include <string.h>
#include "v7_sys.h"

int main(void)
{
    struct v7_sock_req req;
    struct v7_arpentry arr[8];
    int n, i;

    memset(&req, 0, sizeof(req));
    memset(arr, 0, sizeof(arr));
    req.op = V7_SOCKOP_NETARP;
    req.a0 = 0;
    req.a1 = 8;
    req.buf = arr;
    n = v7_socketcall(&req);
    if (n < 0) {
        printf("arp: error %d\n", v7_errno);
        return 1;
    }
    if (n == 0)
        printf("arp: empty cache\n");
    for (i = 0; i < n; i++) {
        printf("%u.%u.%u.%u  %02x:%02x:%02x:%02x:%02x:%02x\n",
            arr[i].ip[0], arr[i].ip[1], arr[i].ip[2], arr[i].ip[3],
            arr[i].mac[0], arr[i].mac[1], arr[i].mac[2],
            arr[i].mac[3], arr[i].mac[4], arr[i].mac[5]);
    }
    printf("REUNIX_ARP_OK\n");
    return 0;
}
