/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_TIME_H
#define _TRUEUNIX_TIME_H

#include <sys/types.h>

struct timespec {
    time_t tv_sec;
    int32_t tv_nsec;
};

#define CLOCK_REALTIME  0
#define CLOCK_MONOTONIC 1

int clock_gettime(int clk_id, struct timespec *tp);
int clock_getres(int clk_id, struct timespec *res);
int nanosleep(const struct timespec *req, struct timespec *rem);

struct tm {
    int tm_sec;
    int tm_min;
    int tm_hour;
    int tm_mday;
    int tm_mon;
    int tm_year;
    int tm_wday;
    int tm_yday;
    int tm_isdst;
};

time_t time(time_t *tloc);
struct tm *localtime(const time_t *timep);
struct tm *gmtime(const time_t *timep);
time_t mktime(struct tm *tm);

#endif
