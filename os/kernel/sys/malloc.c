/* UNIX V7 source code: see /COPYRIGHT or www.tuhs.org for details. */
/* Changes: Copyright (c) 1999 Robert Nordier. All rights reserved. */
/* Changed Codebase (ReUnix project): Mechanically modernized to C11. */

#include "../h/param.h"
#include "../h/systm.h"
#include "../h/map.h"

/*
 * Allocate 'size' units from the given
 * map. Return the base of the allocated
 * space.
 * In a map, the addresses are increasing and the
 * list is terminated by a 0 size.
 * The core map unit is 4096 bytes; the swap map unit
 * is 512 bytes.
 * Algorithm is first-fit.
 */
int malloc(struct map *mp, int size)
{
	register unsigned int a;
	register struct map *bp;

	if (size <= 0)
		return(0);
	for (bp=mp; bp->m_size; bp++) {
		if (bp->m_size >= (unsigned int)size) {
			a = bp->m_addr;
			bp->m_addr += (unsigned int)size;
			if ((bp->m_size -= (unsigned int)size) == 0) {
				do {
					bp++;
					(bp-1)->m_addr = bp->m_addr;
				} while (((bp-1)->m_size = bp->m_size));
			}
			return((int)a);
		}
	}
	return(0);
}

/*
 * Free the previously allocated space aa
 * of size units into the specified map.
 * Sort aa into map and combine on
 * one or both ends if possible.
 */
void mfree(struct map *mp, int size, register int a)
{
	register struct map *bp;
	register unsigned int t;
	register unsigned int ua = (unsigned int)a;
	register unsigned int usize = (unsigned int)size;

	if (size <= 0)
		return;
	if ((bp = mp)==coremap && runin) {
		runin = 0;
		wakeup((caddr_t)&runin);	/* Wake scheduler when freeing core */
	}
	for (; bp->m_addr<=ua && bp->m_size!=0; bp++);
	if (bp>mp && (bp-1)->m_addr+(bp-1)->m_size == ua) {
		(bp-1)->m_size += usize;
		if (ua+usize == bp->m_addr) {
			(bp-1)->m_size += bp->m_size;
			while (bp->m_size) {
				bp++;
				(bp-1)->m_addr = bp->m_addr;
				(bp-1)->m_size = bp->m_size;
			}
		}
	} else {
		if (ua+usize == bp->m_addr && bp->m_size) {
			bp->m_addr -= usize;
			bp->m_size += usize;
		} else if (usize) {
			do {
				t = bp->m_addr;
				bp->m_addr = ua;
				ua = t;
				t = bp->m_size;
				bp->m_size = usize;
				bp++;
			} while ((usize = t));
		}
	}
}
