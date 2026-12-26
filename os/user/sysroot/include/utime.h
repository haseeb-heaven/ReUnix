/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_UTIME_H
#define _TRUEUNIX_UTIME_H

#include <sys/types.h>

struct utimbuf {
    time_t actime;
    time_t modtime;
};

int utime(const char *path, const struct utimbuf *times);

#endif
