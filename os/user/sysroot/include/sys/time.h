/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_SYS_TIME_H
#define _TRUEUNIX_SYS_TIME_H

#include <sys/types.h>

struct timeval {
    time_t tv_sec;
    int32_t tv_usec;
};

int gettimeofday(struct timeval *tv, void *tz);

#endif
