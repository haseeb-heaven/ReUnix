/* UNIX V7 source code: see /COPYRIGHT or www.tuhs.org for details. */
/* Changes: Copyright (c) 1999 Robert Nordier. All rights reserved. */
/* Changed Codebase (ReUnix project): Mechanically modernized to C11 and added
 * Thompson-Ritchie Kernel -- ReUnix boot banner. */

#include "../h/param.h"
#include "../h/systm.h"
#include "../h/acct.h"
#include "../h/dir.h"
#include "../h/user.h"
#include "../h/inode.h"
#include "../h/proc.h"
#include "../h/seg.h"
#include "../h/map.h"
#include "../h/reg.h"
#include "../h/buf.h"
#include "reunix/mem_discovery.h"

extern int kend, phymem;
extern unsigned int extra_core_pts, e820_count;
extern struct reunix_e820_entry e820_entries[REUNIX_E820_MAX_ENTRIES];

unsigned int reunix_mem_detected_pages = 0U;
unsigned int reunix_mem_usable_pages = 0U;
unsigned int reunix_mem_reserved_pages = 0U;

/*
 * Icode is the hex bootstrap
 * program executed in user mode
 * to bring up the system.
 */
int icode[] =
{
	0x186a106a,	/* push $initp; push $init */
	0xbb8006a,	/* push $0; mov $11,eax */
	0xcd000000,	/* int $0x30 */
	0xfeeb30,	/* jmp . */
	0x18,		/* initp: init; 0 */
	0x0,
	0x6374652f,	/* init: </etc/init\0> */
	0x696e692f,
	0x74
};
int	szicode = sizeof(icode);

/*
 * Machine-dependent startup code
 */
void startup(void)
{
	int j;
	struct reunix_mem_region reserved[3];
	struct reunix_mem_discovery_result mem_res;

        outb(0x3f2, 0xc); /* XXX turn floppy drive motor off */
	printf("Thompson-Ritchie Kernel -- ReUnix\n");

	/*
	 * free all verified usable core pages, excluding kernel, BIOS/VGA hole,
	 * and extra core page tables placed at 0x100000 (page 256).
	 */
	j = btoc(kend) + 10;
	reserved[0].start_page = 16U;
	reserved[0].page_count = j > 16 ? (unsigned int)(j - 16) : 0U;
	reserved[1].start_page = 160U;
	reserved[1].page_count = 96U;
	reserved[2].start_page = 256U;
	reserved[2].page_count = extra_core_pts;

	reunix_mem_discover(e820_entries, e820_count, (unsigned int)phymem,
			    reserved, 3U, &mem_res);

	for (unsigned int r = 0U; r < mem_res.region_count; r++) {
		mfree(coremap, (int)mem_res.regions[r].page_count,
		      (int)mem_res.regions[r].start_page);
	}

	reunix_mem_detected_pages = mem_res.detected_pages;
	reunix_mem_usable_pages = mem_res.usable_pages;
	reunix_mem_reserved_pages = mem_res.reserved_pages;
	maxmem = (int)mem_res.usable_pages;

	printf("mem = %u KiB (detected=%u MiB, usable=%u MiB, reserved=%u MiB)\n",
	       mem_res.usable_pages * 4U,
	       mem_res.detected_pages >> 8,
	       mem_res.usable_pages >> 8,
	       mem_res.reserved_pages >> 8);
	if (MAXMEM < maxmem)
		maxmem = MAXMEM;
	mfree(swapmap, nswap, 1);
	swplo--;
}

/*
 * set up a physical address
 * into users virtual address space.
 */
void sysphys(void)
{
	if(!suser())
		return;
	u.u_error = EINVAL;
}

/*
 * Start the clock.
 */
void clkstart(void)
{
	unsigned c = (0x1234dd + HZ / 2) / HZ;

	void readrtc(void);
	/* 8253 pit counter 0 mode 3 */
	cli();
	outb(0x43, 0x36);
	outb(0x40, c);
	outb(0x40, c >> 8);
	sti();
	spl0();
}

/*
 * Let a process handle a signal by simulating a call
 */
void sendsig(caddr_t p, int signo)
{
	register unsigned n;
	(void)signo;

	n = u.u_ar0[ESP] - 4;
	grow(n);
	suword((caddr_t)n, u.u_ar0[EIP]);
	u.u_ar0[ESP] = n;
	u.u_ar0[EFL] &= ~TBIT;
	u.u_ar0[EIP] = (int)p;
}

/*
 * Set the time from the real time clock.
 */
void readrtc(void)
{
        static short days[] = {
    		0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334
	};
	int yr, mt, dm, hr, mn, sc;

	if ((inrtc(0xd) & 0x80) == 0)
		return;
	while (inrtc(0xa) & 0x80)
		;
	sc = getrtc(0);
	mn = getrtc(2);
	hr = getrtc(4);
	dm = getrtc(7);
	mt = getrtc(8);
	yr = getrtc(9);
	yr += yr >= 70 ? -70 : 30;
	time =	(((yr * 365 + (yr + 1) / 4 +
		days[mt - 1] + ((yr + 2) % 4 == 0 && mt >= 3) +
		dm - 1) * 24 + hr) * 60 + mn) * 60 + sc;
	time += TIMEZONE * 60;
}

int getrtc(int addr)
{
	int x;

	x = inrtc(addr);
	return (x >> 4) * 10 + (x & 15);
}

int inrtc(int addr)
{
	outb(0x70, addr);
	return inb(0x71);
}
