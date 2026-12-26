/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_SYS_IOCTL_H
#define _TRUEUNIX_SYS_IOCTL_H

#include <stdint.h>

#define TIOCGWINSZ 0x5413
#define TIOCSWINSZ 0x5414

struct winsize {
    uint16_t ws_row;
    uint16_t ws_col;
    uint16_t ws_xpixel;
    uint16_t ws_ypixel;
};

int ioctl(int fd, unsigned long request, ...);

#define FIONREAD 0x541B
#define FIONBIO 0x5421
#define TIOCSPGRP 0x5410
#define TIOCGPGRP 0x540F
#define TIOCOUTQ 0x5411
#endif
