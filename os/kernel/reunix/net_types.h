/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Fixed-width types and byte helpers for the ReUnix portable network stack.
 * The protocol core only includes this header so it can be built both into
 * the freestanding V7 kernel and into host unit tests.
 */
#ifndef REUNIX_NET_TYPES_H
#define REUNIX_NET_TYPES_H

typedef unsigned char net_u8;
typedef unsigned short net_u16;
typedef unsigned int net_u32;

static inline net_u16 net_get16(const net_u8 *p)
{
	return (net_u16)(((net_u16)p[0] << 8) | (net_u16)p[1]);
}

static inline void net_put16(net_u8 *p, net_u16 v)
{
	p[0] = (net_u8)(v >> 8);
	p[1] = (net_u8)(v & 0xff);
}

static inline net_u32 net_get32(const net_u8 *p)
{
	return ((net_u32)p[0] << 24) | ((net_u32)p[1] << 16) |
	    ((net_u32)p[2] << 8) | (net_u32)p[3];
}

static inline void net_put32(net_u8 *p, net_u32 v)
{
	p[0] = (net_u8)(v >> 24);
	p[1] = (net_u8)((v >> 16) & 0xff);
	p[2] = (net_u8)((v >> 8) & 0xff);
	p[3] = (net_u8)(v & 0xff);
}

static inline void net_memcpy(net_u8 *d, const net_u8 *s, int n)
{
	int i;

	for (i = 0; i < n; i++)
		d[i] = s[i];
}

static inline void net_memset(net_u8 *d, int c, int n)
{
	int i;

	for (i = 0; i < n; i++)
		d[i] = (net_u8)c;
}

static inline int net_memcmp(const net_u8 *a, const net_u8 *b, int n)
{
	int i;

	for (i = 0; i < n; i++) {
		if (a[i] != b[i])
			return (int)a[i] - (int)b[i];
	}
	return 0;
}

#endif
