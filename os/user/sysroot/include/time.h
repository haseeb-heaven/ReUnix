/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_TIME_H
#define _TRUEUNIX_TIME_H

#include <sys/types.h>

struct timespec {
    time_t tv_sec;
    int32_t tv_nsec;
};

time_t time(time_t *tloc);

#endif
