/* ReUnix V7 compatibility header for Microwindows. */
#ifndef V7COMPAT_FCNTL_H
#define V7COMPAT_FCNTL_H

#include <v7_sys.h>

#define O_RDONLY V7_O_RDONLY
#define O_WRONLY V7_O_WRONLY
#define O_RDWR V7_O_RDWR
#define O_ACCMODE 3
#define O_CREAT 0100
#define O_EXCL 0200
#define O_TRUNC 01000
#define O_APPEND 0
#define O_BINARY 0

int open(const char *path, int flags, ...);

#endif
