/* UNIX V7 source code: see /COPYRIGHT or www.tuhs.org for details. */
/* Changes: Copyright (c) 1999 Robert Nordier. All rights reserved. */
/* Changed Codebase (ReUnix project): Mechanically modernized to C11 and added
 * COM1 serial mirror in kputchar() for headless QEMU diagnostics. */

#include "../h/param.h"
#include "../h/systm.h"
#include "../h/seg.h"
#include "../h/buf.h"
#include "../h/conf.h"
#include "../h/dir.h"
#include "../h/user.h"
#include "../h/proc.h"

/*
 * In case console is off,
 * panicstr contains argument to last
 * call to panic.
 */

const char *panicstr;

/*
 * Scaled down version of C Library printf.
 * Only %s %u %d (==%u) %o %x %D are recognized.
 * Used to print diagnostic information
 * directly on console tty.
 * Since it is not interrupt driven,
 * all system activities are pretty much
 * suspended.
 * Printf should not be used for chit-chat.
 */
/* VARARGS 1 */
static void uart_wait(void)
{
	int spin = 100000;

	while ((inb(0x3f8 + 5) & 0x20) == 0 && --spin > 0)
		;
}

static void kputchar(int c)
{
	if (c == '\n') {
		uart_wait();
		outb(0x3f8, '\r');
	}
	uart_wait();
	outb(0x3f8, c);
	putchar(c);
}

void printf(const char *fmt, ...)
{
	register int c;
	__builtin_va_list ap;
	char *s;
	int d;

	__builtin_va_start(ap, fmt);
loop:
	while((c = *fmt++) != '%') {
		if(c == '\0') {
			__builtin_va_end(ap);
			return;
		}
		kputchar(c);
	}
	c = *fmt++;
	if (c == 'd') {
		d = __builtin_va_arg(ap, int);
		if (d < 0) {
			kputchar('-');
			d = -d;
		}
		printn((unsigned long)d, 10);
	} else if (c == 'u' || c == 'o' || c == 'x') {
		printn((unsigned long)__builtin_va_arg(ap, unsigned int),
		       c=='o'? 8: (c=='x'? 16:10));
	} else if(c == 's') {
		s = __builtin_va_arg(ap, char *);
		while((c = *s++) != 0)
			kputchar(c);
	} else if (c == 'D') {
		printn(__builtin_va_arg(ap, unsigned long), 10);
	}
	goto loop;
}

/*
 * Print an unsigned integer in base b.
 */
void printn(unsigned long n, int b)
{
	register unsigned long a;	/* XXX */

	if((a = n / (unsigned long)b) != 0)
		printn(a, b);
	kputchar("0123456789ABCDEF"[(int)(n % (unsigned long)b)]);
}

/*
 * Panic is called on unresolvable
 * fatal errors.
 * It syncs, prints "panic: mesg" and
 * then loops.
 */
void panic(const char *s)
{
	char comm[DIRSIZ + 1];
	int i;

	panicstr = s;
	printf("panic: %s\n", s);
	if (u.u_procp != NULL) {
		for (i = 0; i < DIRSIZ && u.u_procp->p_comm[i] != '\0'; i++)
			comm[i] = u.u_procp->p_comm[i];
		comm[i] = '\0';
		printf("panic: pid=%d comm=%s\n", u.u_procp->p_pid, comm);
	}
	update();
	printf("panic: halted\n");
	halt();
}

/*
 * prdev prints a warning message of the
 * form "mesg on dev x/y".
 * x and y are the major and minor parts of
 * the device argument.
 */
void prdev(const char *str, dev_t dev)
{

	printf("%s on dev %u/%u\n", str, major(dev), minor(dev));
}

/*
 * deverr prints a diagnostic from
 * a device driver.
 * It prints the device, block number,
 * and an octal word (usually some error
 * status register) passed as argument.
 */
void deverror(register struct buf *bp, int o1, int o2)
{

	prdev("err", bp->b_dev);
	printf("bn=%D er=%o,%o\n", bp->b_blkno, o1, o2);
}
