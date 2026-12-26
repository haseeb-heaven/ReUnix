/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_POLL_H
#define _TRUEUNIX_POLL_H

#include <stdint.h>

#define POLLIN   0x0001
#define POLLPRI  0x0002
#define POLLOUT  0x0004
#define POLLERR  0x0008
#define POLLHUP  0x0010
#define POLLNVAL 0x0020

typedef uint32_t nfds_t;

struct pollfd {
    int   fd;
    short events;
    short revents;
};

int poll(struct pollfd *fds, nfds_t nfds, int timeout_ms);

#endif
