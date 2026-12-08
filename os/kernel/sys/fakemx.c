/* UNIX V7 source code: see /COPYRIGHT or www.tuhs.org for details. */
/* Changed Codebase (ReUnix project): Mechanically modernized to C11. */

/*
 * Fake multiplexor routines to satisfy references
 * if you don't want it.
 */

#include "../h/param.h"
#include "../h/dir.h"
#include "../h/user.h"
#include "../h/tty.h"
#include "../h/inode.h"
#include "../h/mx.h"

void sdata(struct chan *cp)
{
	(void)cp;
}

void mcttstart(struct tty *tp)
{
	(void)tp;
}

void mpxchan(void)
{
	u.u_error = EINVAL;
}

void mcstart(struct chan *p, caddr_t q)
{
	(void)p;
	(void)q;
}

void scontrol(struct chan *chan, int s, int c)
{
	(void)chan;
	(void)s;
	(void)c;
}
