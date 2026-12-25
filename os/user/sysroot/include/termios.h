/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_TERMIOS_H
#define _TRUEUNIX_TERMIOS_H

#include <sys/types.h>

typedef unsigned char cc_t;
typedef unsigned int speed_t;
typedef unsigned int tcflag_t;

#define NCCS 17

struct termios {
    tcflag_t c_iflag;
    tcflag_t c_oflag;
    tcflag_t c_cflag;
    tcflag_t c_lflag;
    cc_t c_line;
    cc_t c_cc[NCCS];
    speed_t c_ispeed;
    speed_t c_ospeed;
};

#define TCSANOW   0
#define TCSADRAIN 1
#define TCSAFLUSH 2

#define TCIFLUSH  0
#define TCOFLUSH  1
#define TCIOFLUSH 2

#define VINTR  0
#define VQUIT  1
#define VERASE 2
#define VKILL  3
#define VEOF   4
#define VSTART 7
#define VSTOP  8

#define ECHO 0000010
#define ICANON 0000002
#define ISIG 0000001
#define ICRNL 0000400
#define OPOST 0000001
#define BRKINT 0000002
#define ISTRIP 0000040
#define INLCR 0000100
#define IGNCR 0000200
#define CS8 0000060
#define CREAD 0000200
#define B9600 0000015
#define B115200 0010002
#define TTYDEF_IFLAG (BRKINT | ISTRIP | ICRNL | IGNCR)
#define TTYDEF_OFLAG OPOST
#define TTYDEF_LFLAG (ECHO | ICANON | ISIG)
#define TTYDEF_CFLAG (CREAD | CS8 | B9600)

int tcgetattr(int fd, struct termios *termios_p);
int tcsetattr(int fd, int optional_actions, const struct termios *termios_p);
int tcflush(int fd, int queue_selector);
int tcdrain(int fd);
int tcflow(int fd, int action);
pid_t tcgetpgrp(int fd);
int tcsetpgrp(int fd, pid_t pgrp);

int posix_openpt(int oflag);
int grantpt(int fildes);
int unlockpt(int fildes);
char *ptsname(int fildes);

#endif
