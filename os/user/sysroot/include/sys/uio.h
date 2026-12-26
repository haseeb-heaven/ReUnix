/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_SYS_UIO_H
#define _TRUEUNIX_SYS_UIO_H

#include <sys/types.h>

struct iovec {
    void *iov_base;
    size_t iov_len;
};

ssize_t readv(int fd, const struct iovec *iov, int iov_count);
ssize_t writev(int fd, const struct iovec *iov, int iov_count);

#endif
