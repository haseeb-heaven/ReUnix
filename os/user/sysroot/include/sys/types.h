/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_SYS_TYPES_H
#define _TRUEUNIX_SYS_TYPES_H

#include <stddef.h>
#include <stdint.h>

typedef int32_t  ssize_t;
typedef int32_t  off_t;
typedef int32_t  pid_t;
typedef int32_t  uid_t;
typedef int32_t  gid_t;
typedef uint32_t mode_t;
typedef uint32_t dev_t;
typedef uint32_t ino_t;
typedef uint32_t nlink_t;
typedef uint32_t socklen_t;
typedef int32_t  time_t;
typedef int32_t  key_t;
typedef int32_t  clock_t;

typedef unsigned long fsblkcnt_t;
typedef unsigned long fsfilcnt_t;

#endif
