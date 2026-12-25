/* ReUnix project code; not part of original Research Unix V7. */
#include <stdio.h>
#include <string.h>
#include "v7_sys.h"

int main(void)
{
    struct v7_sock_req req;
    struct v7_netstats s;

    memset(&req, 0, sizeof(req));
    memset(&s, 0, sizeof(s));
    req.op = V7_SOCKOP_NETSTATS;
    req.a0 = 0;
    req.a1 = (int)sizeof(s);
    req.buf = &s;
    if (v7_socketcall(&req) < 0) {
        printf("netstat: error %d\n", v7_errno);
        return 1;
    }
    printf("Ethernet: rx_frames %u tx_frames %u rx_drop %u\n",
        s.rx_frames, s.tx_frames, s.rx_drop);
    printf("ARP: requests_sent %u replies_sent %u\n",
        s.arp_req_tx, s.arp_rep_tx);
    printf("IPv4: in %u out %u dropped %u\n", s.ip_rx, s.ip_tx, s.ip_drop);
    printf("ICMP: echo_replies_sent %u\n", s.icmp_tx);
    printf("UDP: in %u out %u\n", s.udp_rx, s.udp_tx);
    printf("TCP: in %u out %u retransmits %u\n",
        s.tcp_rx, s.tcp_tx, s.tcp_retrans);
    printf("REUNIX_NETSTAT_OK\n");
    return 0;
}
