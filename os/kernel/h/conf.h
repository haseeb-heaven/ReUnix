/* UNIX V7 source code: see /COPYRIGHT or www.tuhs.org for details. */
/* Changes: Copyright (c) 1999 Robert Nordier. All rights reserved. */
/* Changed Codebase (ReUnix project): Added C11 function pointer prototypes. */

struct buf;
struct tty;

extern struct bdevsw
{
	int	(*d_open)(dev_t dev, int flag);
	int	(*d_close)(dev_t dev, int flag);
	int	(*d_strategy)(struct buf *bp);
	struct buf *d_tab;
} bdevsw[];

extern struct cdevsw
{
	int	(*d_open)(dev_t dev, int flag);
	int	(*d_close)(dev_t dev, int flag);
	int	(*d_read)(dev_t dev);
	int	(*d_write)(dev_t dev);
	int	(*d_ioctl)(dev_t dev, int cmd, caddr_t addr, int flag);
	int	(*d_stop)(struct tty *tp);
	struct tty *d_ttys;
} cdevsw[];

extern struct linesw
{
	int	(*l_open)(dev_t dev, struct tty *tp, caddr_t addr);
	int	(*l_close)(struct tty *tp);
	int	(*l_read)(struct tty *tp);
	int	(*l_write)(struct tty *tp);
	int	(*l_ioctl)(int cmd, struct tty *tp, caddr_t addr);
	int	(*l_rint)(int c, struct tty *tp);
	int	(*l_rend)(void);
	int	(*l_meta)(void);
	int	(*l_start)(struct tty *tp);
	int	(*l_modem)(void);
} linesw[];
