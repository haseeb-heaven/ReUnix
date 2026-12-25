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
static int map_capacity(struct map *mp)
{
	if (mp == coremap)
		return CMAPSIZ;
	if (mp == swapmap)
		return SMAPSIZ;
	return 0;
}

int malloc(struct map *mp, int size)
{
	register unsigned int a;
	register struct map *bp;
	struct map *end;
	unsigned int usize;

	if (size <= 0 || mp == NULL)
		return(0);
	end = mp + map_capacity(mp);
	if (end == mp)
		return(0);
	usize = (unsigned int)size;
	for (bp=mp; bp < end && bp->m_size; bp++) {
		if (bp->m_size >= usize) {
			a = bp->m_addr;
			bp->m_addr += usize;
			if ((bp->m_size -= usize) == 0) {
				do {
					bp++;
					if (bp >= end)
						return(0);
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
	register struct map *end;
	register struct map *scan;
	register unsigned int ua = (unsigned int)a;
	register unsigned int usize = (unsigned int)size;

	if (size <= 0 || mp == NULL || ua + usize < ua)
		return;
	if ((bp = mp)==coremap && runin) {
		runin = 0;
		wakeup((caddr_t)&runin);	/* Wake scheduler when freeing core */
	}
	end = mp + map_capacity(mp);
	if (end == mp)
		return;
	for (; bp < end && bp->m_size!=0 && bp->m_addr<=ua; bp++);
	if (bp >= end)
		return;
	if (bp>mp && (bp-1)->m_addr+(bp-1)->m_size == ua) {
		(bp-1)->m_size += usize;
		if (ua+usize == bp->m_addr) {
			(bp-1)->m_size += bp->m_size;
			scan = bp;
			while (scan->m_size) {
				scan++;
				if (scan >= end)
					return;
				(scan-1)->m_addr = scan->m_addr;
				(scan-1)->m_size = scan->m_size;
			}
		}
	} else {
		if (ua+usize == bp->m_addr && bp->m_size) {
			bp->m_addr -= usize;
			bp->m_size += usize;
		} else if (usize) {
			struct map *last = bp;
			while (last < end && last->m_size != 0)
				last++;
			if (last >= end - 1)
				return;
			for (scan = last; scan > bp; scan--)
				scan[0] = scan[-1];
			bp->m_addr = ua;
			bp->m_size = usize;
		}
	}
}
