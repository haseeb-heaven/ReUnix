/* V7/x86 source code: see www.nordier.com/v7x86 for details. */
/* Copyright (c) 1999 Robert Nordier.  All rights reserved. */
/* Changed Codebase (ReUnix project): Mechanically modernized to C11. */

#include "../h/param.h"
#include "../h/systm.h"
#include "../h/dir.h"
#include "../h/user.h"
#include "../h/proc.h"
#include "../h/text.h"
#include "../h/seg.h"
#include "../h/map.h"

extern int pdir[], upt[];

#define NT  0
#define ND  1
#define NS  2
#define XX  3
#define EXTRA_PD_MAX 16

int uplo;
int uphi;
static int extra_pt_pa[EXTRA_PD_MAX];

/* sutab and estabut */

void sureg(void)
{
	register int i, a, n;
	int taddr, daddr;
	struct text *tp;

	for (i = uplo, uplo = u.u_utab[NT] + u.u_utab[ND]; i > uplo;)
		upt[--i] = 0;
	for (i = uphi, uphi = 1023 - u.u_utab[NS]; i < uphi;)
		upt[++i] = 0;
	for (i = uplo; i <= uphi; i++)
		upt[i] = 0;
	for (i = 1; i < EXTRA_PD_MAX; i++) {
		if (extra_pt_pa[i] > 0) {
			bzero((caddr_t)(PHY + ctob(extra_pt_pa[i])), PGSZ);
			pdir[i] = 0;
		}
	}
	taddr = daddr = u.u_procp->p_addr;
	if ((tp = u.u_procp->p_textp) != NULL)
		taddr = tp->x_caddr;
	taddr *= PGSZ;
	daddr *= PGSZ;
	i = 0;
	a = taddr;
	for (n = u.u_utab[NT]; n--; a += PGSZ)
		upt[i++] = a | u.u_utab[XX];
	a = daddr + USIZE * PGSZ;
	for (n = u.u_utab[ND]; n--; a += PGSZ)
		upt[i++] = a | 7;
	i = uphi;
	for (n = u.u_utab[NS]; n--; a += PGSZ)
		upt[++i] = a | 7;
	for (i = 0; i < U_MAX_MMAPS; i++) {
		unsigned int pte_flags = 0;
		unsigned short j;

		if (u.u_mmaps[i].npages == 0)
			continue;
		if (u.u_mmaps[i].prot & 2)
			pte_flags = 7;
		else if (u.u_mmaps[i].prot & 5)
			pte_flags = 5;
		for (j = 0; j < u.u_mmaps[i].npages; j++) {
			unsigned int vp = u.u_mmaps[i].vpage + j;
			unsigned int pd = vp >> 10;
			unsigned int pt_idx = vp & 1023U;
			unsigned int val = pte_flags
			    ? ((u.u_mmaps[i].paddr + j) * PGSZ) | pte_flags
			    : 0;

			if (pd == 0) {
				if (vp >= (unsigned int)uplo && vp <= (unsigned int)uphi)
					upt[vp] = val;
			} else if (pd < EXTRA_PD_MAX && val != 0) {
				unsigned int *pt;
				if (extra_pt_pa[pd] == 0) {
					extra_pt_pa[pd] = malloc(coremap, 1);
					if (extra_pt_pa[pd] > 0)
						clearseg(extra_pt_pa[pd]);
				}
				if (extra_pt_pa[pd] > 0) {
					pdir[pd] = ctob(extra_pt_pa[pd]) | 7;
					pt = (unsigned int *)(PHY + ctob(extra_pt_pa[pd]));
					pt[pt_idx] = val;
				}
			}
		}
	}
	invd();
}

int estabur(unsigned nt, unsigned nd, unsigned ns, int sep, int xrw)
{
	(void)sep;
	if (nt + nd + ns > 1023)
		goto err;
	if (nt + nd + ns + USIZE > maxmem)
		goto err;
	u.u_utab[NT] = nt;
	u.u_utab[ND] = nd;
	u.u_utab[NS] = ns;
	u.u_utab[XX] = xrw;
	sureg();
	return (0);
err:
	u.u_error = ENOMEM;
	return (-1);
}

int extra_pt_ensure(unsigned int vpage, unsigned int npages)
{
	unsigned int pd = vpage >> 10;
	unsigned int last_pd = (vpage + npages - 1U) >> 10;

	if (npages == 0U || last_pd < pd || last_pd >= EXTRA_PD_MAX)
		return -1;
	for (; pd <= last_pd; pd++) {
		if (pd == 0)
			continue;
		if (extra_pt_pa[pd] == 0) {
			extra_pt_pa[pd] = malloc(coremap, 1);
			if (extra_pt_pa[pd] == 0)
				return -1;
			clearseg(extra_pt_pa[pd]);
		}
	}
	return 0;
}

void clearseg(int d)
{
	unsigned xd;

	xd = PHY + ctob(d);
	bzero((caddr_t)xd, PGSZ);
}

void copyseg(int s, int d)
{
	unsigned xs, xd;

	if (s == d)
		return;
	xs = PHY + ctob(s);
	xd = PHY + ctob(d);
	bcopy((caddr_t)xs, (caddr_t)xd, PGSZ);
}

unsigned physaddr(unsigned addr)
{
	unsigned d, t, o, x, z;
	unsigned *pt;

	d = addr >> 22;
	t = (addr >> 12) & 1023;
	o = addr & 4095;
	x = 0;
	z = 0;
	if ((pdir[d] & 1U) == 0U)
		return 0;
	pt = (unsigned *)((PHY + pdir[d]) & ~4095U);
	x = pt[t] & ~4095;
	if ((pt[t] & 1U) == 0U)
		return 0;
	z = x + o;
	return z;
}
