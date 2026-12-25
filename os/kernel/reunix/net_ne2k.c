/* ReUnix project code; not part of original Research Unix V7. */
/*
 * NE2000 ISA Ethernet driver (QEMU ne2k_isa, iobase 0x300).
 * PIO-only remote-DMA model with polled receive; no interrupts and no ISA
 * DMA controller are used. Receive ring: pages 0x46..0x80; transmit buffer
 * at page 0x40. Byte-wide transfers (DCR byte mode) keep the driver simple.
 */
#include "../h/param.h"
#include "../h/systm.h"
#include "../h/dir.h"
#include "../h/user.h"
#include "net_proto.h"
#include "../h/net.h"

#define NE_BASE   0x300
#define NE_CR     0x00
#define NE_PSTART 0x01
#define NE_PSTOP  0x02
#define NE_BNRY   0x03
#define NE_TPSR   0x04
#define NE_TBCR0  0x05
#define NE_TBCR1  0x06
#define NE_ISR    0x07
#define NE_RSAR0  0x08
#define NE_RSAR1  0x09
#define NE_RBCR0  0x0a
#define NE_RBCR1  0x0b
#define NE_RCR    0x0c
#define NE_TCR    0x0d
#define NE_DCR    0x0e
#define NE_IMR    0x0f
#define NE_DATA   0x10
#define NE_RESET  0x1f

#define NE_PSTART_PAGE 0x46
#define NE_PSTOP_PAGE  0x80
#define NE_TX_PAGE     0x40

#define NE_ISR_PRX 0x01
#define NE_ISR_PTX 0x02
#define NE_ISR_RXE 0x04
#define NE_ISR_TXE 0x08
#define NE_ISR_OVW 0x10
#define NE_ISR_CNT 0x20
#define NE_ISR_RDC 0x40
#define NE_ISR_RST 0x80

static int ne_present;
static unsigned char ne_mac[6];
static unsigned char ne_rxbuf[NET_FRAME_MAX];
static int ne_next_page;

static int ne_in(int reg)
{
	return inb(NE_BASE + reg) & 0xff;
}

static void ne_out(int reg, int val)
{
	outb(NE_BASE + reg, val & 0xff);
}

static int ne_wait_isr(int mask)
{
	int i;

	for (i = 0; i < 200000; i++) {
		if (ne_in(NE_ISR) & mask)
			return 1;
	}
	return 0;
}

static void ne_remote_read(unsigned int addr, unsigned char *dst, int len)
{
	int i;

	while (len > 0) {
		int chunk = len;
		unsigned int limit = NE_PSTOP_PAGE * 256U;

		if (addr + (unsigned int)chunk > limit)
			chunk = (int)(limit - addr);
		if (chunk <= 0)
			break;
		ne_out(NE_CR, 0x22);	/* page 0, start, no DMA */
		ne_out(NE_ISR, NE_ISR_RDC);
		ne_out(NE_RSAR0, addr & 0xff);
		ne_out(NE_RSAR1, (addr >> 8) & 0xff);
		ne_out(NE_RBCR0, chunk & 0xff);
		ne_out(NE_RBCR1, (chunk >> 8) & 0xff);
		ne_out(NE_CR, 0x0a);	/* start, remote read */
		for (i = 0; i < chunk; i++)
			dst[i] = (unsigned char)inb(NE_BASE + NE_DATA);
		ne_out(NE_CR, 0x22);
		addr += (unsigned int)chunk;
		dst += chunk;
		len -= chunk;
		if (addr >= NE_PSTOP_PAGE * 256U)
			addr = NE_PSTART_PAGE * 256U;
	}
}

static void ne_remote_write(unsigned int addr, const unsigned char *src,
    int len)
{
	int i;

	ne_out(NE_CR, 0x22);
	ne_out(NE_ISR, NE_ISR_RDC);
	ne_out(NE_RSAR0, addr & 0xff);
	ne_out(NE_RSAR1, (addr >> 8) & 0xff);
	ne_out(NE_RBCR0, len & 0xff);
	ne_out(NE_RBCR1, (len >> 8) & 0xff);
	ne_out(NE_CR, 0x12);	/* start, remote write */
	for (i = 0; i < len; i++)
		outb(NE_BASE + NE_DATA, src[i]);
	ne_wait_isr(NE_ISR_RDC);
	ne_out(NE_ISR, NE_ISR_RDC);
	ne_out(NE_CR, 0x22);
}

int ne2k_init(void)
{
	unsigned char prom[32];
	int i;
	int good;

	ne_present = 0;
	/* Reset pulse. */
	outb(NE_BASE + NE_RESET, (int)inb(NE_BASE + NE_RESET));
	if (!ne_wait_isr(NE_ISR_RST))
		return -1;
	ne_out(NE_ISR, 0xff);
	ne_out(NE_CR, 0x21);	/* stop, page 0, no DMA */
	ne_out(NE_DCR, 0x48);	/* byte-wide transfers */
	ne_out(NE_RBCR0, 0);
	ne_out(NE_RBCR1, 0);
	ne_out(NE_IMR, 0);
	ne_out(NE_ISR, 0xff);
	/* Read the 32-byte PROM (first 6 bytes are the MAC address). */
	ne_out(NE_RCR, 0x20);	/* monitor */
	ne_out(NE_TCR, 0x02);
	ne_out(NE_RBCR0, 32);
	ne_out(NE_RBCR1, 0);
	ne_out(NE_RSAR0, 0);
	ne_out(NE_RSAR1, 0);
	ne_out(NE_CR, 0x0a);
	for (i = 0; i < 32; i++)
		prom[i] = (unsigned char)inb(NE_BASE + NE_DATA);
	ne_out(NE_CR, 0x21);
	/* QEMU and real NE2000 boards store the PROM bytes duplicated in
	 * 16-bit words, so the MAC octets are at even offsets. */
	good = 0;
	for (i = 0; i < 6; i++) {
		if (prom[2 * i] != 0xff && prom[2 * i] != 0x00)
			good = 1;
		ne_mac[i] = prom[2 * i];
	}
	if (!good)
		return -1;
	/* Program the physical address filter (page 1). */
	ne_out(NE_CR, 0x61);	/* stop, page 1 */
	for (i = 0; i < 6; i++)
		ne_out(0x01 + i, ne_mac[i]);
	ne_out(NE_CR, 0x21);	/* stop, page 0 */
	ne_out(NE_PSTART, NE_PSTART_PAGE);
	ne_out(NE_PSTOP, NE_PSTOP_PAGE);
	ne_out(NE_BNRY, NE_PSTART_PAGE);
	ne_out(NE_TCR, 0x02);
	ne_out(NE_RCR, 0x1c);	/* promiscuous + broadcast + multicast */
	ne_out(NE_ISR, 0xff);
	ne_out(NE_IMR, 0);
	ne_out(NE_CR, 0x62);	/* page 1, start */
	ne_out(0x07, NE_PSTART_PAGE + 1);	/* CURR page */
	ne_out(NE_CR, 0x22);	/* start, page 0, no DMA */
	ne_next_page = NE_PSTART_PAGE;
	ne_present = 1;
	return 0;
}

int ne2k_send(void *ctx, const net_u8 *frame, int len)
{
	unsigned char pad[64];
	const unsigned char *p = frame;
	int flen = len;

	(void)ctx;
	if (!ne_present || len <= 0 || len > NET_FRAME_MAX)
		return -1;
	if (flen < 60) {
		int i;

		for (i = 0; i < flen; i++)
			pad[i] = frame[i];
		for (; i < 60; i++)
			pad[i] = 0;
		p = pad;
		flen = 60;
	}
	/* Wait for any previous transmit to finish. */
	if (ne_in(NE_ISR) & NE_ISR_PTX)
		ne_out(NE_ISR, NE_ISR_PTX);
	ne_remote_write(NE_TX_PAGE * 256U, p, flen);
	ne_out(NE_CR, 0x22);	/* page 0, start, no DMA */
	ne_out(NE_TPSR, NE_TX_PAGE);
	ne_out(NE_TBCR0, flen & 0xff);
	ne_out(NE_TBCR1, (flen >> 8) & 0xff);
	ne_out(NE_CR, 0x26);	/* start + transmit packet */
	if (!ne_wait_isr(NE_ISR_PTX)) {
		ne_out(NE_ISR, NE_ISR_PTX | NE_ISR_TXE);
		return -1;
	}
	ne_out(NE_ISR, NE_ISR_PTX);
	return len;
}

const unsigned char *ne2k_mac(void)
{
	return ne_mac;
}

void ne2k_poll(void)
{
	int guard = 0;

	if (!ne_present)
		return;
	while (guard++ < 32) {
		int curr;
		int bnry;
		unsigned int addr;
		unsigned char hdr[4];
		int plen;
		int next_page;

		ne_out(NE_CR, 0x62);	/* page 1 */
		curr = ne_in(0x07);	/* CURR at +7 */
		ne_out(NE_CR, 0x22);	/* page 0 */
		bnry = ne_in(NE_BNRY);
		{
			int expected = bnry + 1;

			if (expected >= NE_PSTOP_PAGE)
				expected = NE_PSTART_PAGE;
			if (curr == expected)
				break;
			addr = (unsigned int)expected * 256U;
		}
		ne_remote_read(addr, hdr, 4);
		next_page = hdr[1];
		plen = (hdr[2] | (hdr[3] << 8)) - 4;
		if (plen < 14 || plen > NET_FRAME_MAX ||
		    next_page < NE_PSTART_PAGE || next_page > NE_PSTOP_PAGE) {
			/* Corrupt ring descriptor: resynchronize to CURR. */
			int np = curr - 1;

			if (np < NE_PSTART_PAGE)
				np = NE_PSTOP_PAGE - 1;
			ne_out(NE_BNRY, np);
			ne_next_page = curr;
			break;
		}
		if (addr + 4 <= NE_PSTOP_PAGE * 256U)
			;
		ne_remote_read(addr + 4, ne_rxbuf, plen);
		bnry = next_page - 1;
		if (bnry < NE_PSTART_PAGE)
			bnry = NE_PSTOP_PAGE - 1;
		ne_out(NE_BNRY, bnry);
		ne_next_page = next_page;
		if ((hdr[0] & 0x01) != 0)
			net_stack_input(net_kernel_stack(), ne_rxbuf, plen,
			    net_kernel_now_ms());
	}
}
