/* UNIX V7 source code: see /COPYRIGHT or www.tuhs.org for details. */
/* Changes: Copyright (c) 1999 Robert Nordier. All rights reserved. */
/* Changed Codebase (ReUnix project): Mechanically modernized to C11. */

/*
 *	Memory special file
 *	minor device 0 is physical memory
 *	minor device 1 is kernel memory
 *	minor device 2 is EOF/RATHOLE
 */

#include "../h/param.h"
#include "../h/systm.h"
#include "../h/dir.h"
#include "../h/user.h"
#include "../h/conf.h"

extern int end;

static int mmvaloff(int k);

int mmread(dev_t dev)
{
	register int k, c = 0;

	if (minor(dev) == 2)
		return 0;
	/* ReUnix: /dev/mem and /dev/kmem are root-only regardless of node mode. */
	if (!suser())
		return 0;
	k = minor(dev) == 1;
	do
		if (mmvaloff(k))
			c = *(caddr_t)((k ? 0 : PHY) + u.u_offset);
	while (u.u_error == 0 && passc(c) >= 0);
	return 0;
}

int mmwrite(dev_t dev)
{
	register int k, c;

	if (minor(dev) == 2) {
		u.u_count = 0;
		return 0;
	}
	/* ReUnix: /dev/mem and /dev/kmem are root-only regardless of node mode. */
	if (!suser())
		return 0;
	k = minor(dev) == 1;
	while (u.u_error == 0 && (c = cpass()) >= 0)
		if (mmvaloff(k))
			*(caddr_t)((k ? 0 : PHY) + u.u_offset) = c;
	return 0;
}

static int mmvaloff(int k)
{
	if (!k) {
		if (u.u_offset < 0x1000000)
			return 1;
	} else if ((u.u_offset >= KBASE && u.u_offset < (off_t)&end) ||
		   (u.u_offset >= (off_t)&u && u.u_offset < KSTK))
		return 1;
	u.u_error = ENXIO;
	return 0;
}
