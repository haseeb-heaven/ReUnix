/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Kernel networking glue: owns the single net_stack instance, configures the
 * QEMU user-mode defaults (10.0.2.15/24 via 10.0.2.2), polls the NE2000 ISA
 * NIC from process context, and maintains a millisecond clock via a V7
 * timeout callout. No interrupt-driven DMA is used.
 */
#include "../h/param.h"
#include "../h/systm.h"
#include "../h/dir.h"
#include "../h/user.h"
#include "net_proto.h"
#include "../h/net.h"

static struct net_stack net0;
static unsigned int net_ms;

void net_clock_tick(void)
{
	net_ms += (unsigned int)(1000 / HZ);
}

void net_kernel_init(void)
{
	static const unsigned char ip[4] = { 10, 0, 2, 15 };
	static const unsigned char mask[4] = { 255, 255, 255, 0 };
	static const unsigned char gw[4] = { 10, 0, 2, 2 };

	net_stack_init(&net0, ne2k_mac());
	net_set_addr(&net0, ip, mask, gw);
	if (ne2k_init() == 0) {
		net_if_set(&net0, ne2k_send, 0, ne2k_mac());
		net0.nif.up = 1;
	}
}

void net_kernel_poll(void)
{
	ne2k_poll();
	net_stack_tick(&net0, net_ms);
}

unsigned int net_kernel_now_ms(void)
{
	return net_ms;
}

struct net_stack *net_kernel_stack(void)
{
	return &net0;
}

int net_kernel_conf(struct k_netconf *c, int set)
{
	int i;

	if (set) {
		net_set_addr(&net0, c->ip, c->mask, c->gw);
		for (i = 0; i < 4; i++) {
			c->ip[i] = net0.ip[i];
			c->mask[i] = net0.mask[i];
			c->gw[i] = net0.gw[i];
		}
	} else {
		for (i = 0; i < 4; i++) {
			c->ip[i] = net0.ip[i];
			c->mask[i] = net0.mask[i];
			c->gw[i] = net0.gw[i];
		}
	}
	for (i = 0; i < 8; i++)
		c->mac[i] = i < 6 ? net0.mac[i] : 0;
	c->up = net0.nif.up ? 1 : 0;
	return 0;
}

void net_kernel_stats(struct k_netstats *s)
{
	s->rx_frames = net0.stats.rx_frames;
	s->tx_frames = net0.stats.tx_frames;
	s->rx_drop = net0.stats.rx_drop;
	s->arp_req_tx = net0.stats.arp_req_tx;
	s->arp_rep_tx = net0.stats.arp_rep_tx;
	s->ip_rx = net0.stats.ip_rx;
	s->ip_tx = net0.stats.ip_tx;
	s->ip_drop = net0.stats.ip_drop;
	s->icmp_tx = net0.stats.icmp_tx;
	s->udp_tx = net0.stats.udp_tx;
	s->udp_rx = net0.stats.udp_rx;
	s->tcp_tx = net0.stats.tcp_tx;
	s->tcp_rx = net0.stats.tcp_rx;
	s->tcp_retrans = net0.stats.tcp_retrans;
}

int net_kernel_arp_dump(struct k_arpentry *arr, int max)
{
	int i;
	int n = 0;

	for (i = 0; i < NET_ARP_TABLE && n < max; i++) {
		int j;

		if (!net0.arp[i].valid)
			continue;
		for (j = 0; j < 4; j++)
			arr[n].ip[j] = net0.arp[i].ip[j];
		for (j = 0; j < 8; j++)
			arr[n].mac[j] = j < 6 ? net0.arp[i].mac[j] : 0;
		arr[n].valid = 1;
		n++;
	}
	return n;
}

int net_kernel_route_dump(struct k_routeentry *arr, int max)
{
	int i;
	int n = 0;

	for (i = 0; i < NET_ROUTES && n < max; i++) {
		int j;

		if (!net0.routes[i].valid)
			continue;
		for (j = 0; j < 4; j++) {
			arr[n].dst[j] = net0.routes[i].dst[j];
			arr[n].mask[j] = net0.routes[i].mask[j];
			arr[n].gw[j] = net0.routes[i].gw[j];
		}
		arr[n].valid = 1;
		n++;
	}
	return n;
}

void net_kernel_route_add(const struct k_routeentry *r)
{
	net_route_add(&net0, r->dst, r->mask, r->gw);
}
