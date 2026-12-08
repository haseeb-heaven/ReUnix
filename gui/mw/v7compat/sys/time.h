/* ReUnix V7 compatibility header for Microwindows. */
#ifndef V7COMPAT_SYS_TIME_H
#define V7COMPAT_SYS_TIME_H

struct timeval {
    long tv_sec;
    long tv_usec;
};

struct timezone {
    int tz_minuteswest;
    int tz_dsttime;
};

int gettimeofday(struct timeval *tv, struct timezone *tz);


#define FD_SETSIZE 1024

typedef struct {
    unsigned int fds_bits[32];
} fd_set;

#define FD_ZERO(set) do { int _fd_i; for (_fd_i = 0; _fd_i < 32; _fd_i++) (set)->fds_bits[_fd_i] = 0; } while (0)
#define FD_SET(n, set) ((set)->fds_bits[(n) / 32] |= 1U << ((n) % 32))
#define FD_CLR(n, set) ((set)->fds_bits[(n) / 32] &= ~(1U << ((n) % 32)))
#define FD_ISSET(n, set) (((set)->fds_bits[(n) / 32] & (1U << ((n) % 32))) != 0)

int select(int nfds, fd_set *readfds, fd_set *writefds, fd_set *exceptfds,
           struct timeval *timeout);

#endif
