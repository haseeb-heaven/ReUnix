/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_LIMITS_H
#define _TRUEUNIX_LIMITS_H

#define CHAR_BIT   8
#define SCHAR_MIN  (-128)
#define SCHAR_MAX  127
#define UCHAR_MAX  255
#define SHRT_MIN   (-32768)
#define SHRT_MAX   32767
#define USHRT_MAX  65535
#define INT_MIN    (-2147483647 - 1)
#define INT_MAX    2147483647
#define UINT_MAX   4294967295U
#define LONG_MIN   INT_MIN
#define LONG_MAX   INT_MAX
#define ULONG_MAX  UINT_MAX
#define PATH_MAX   256
#define NAME_MAX   14

#define SSIZE_MAX 2147483647
#define PAGESIZE 4096
#define SYMLINK_MAX 4095
#define MB_LEN_MAX 4
#define OPEN_MAX 64
#define _POSIX_PATH_MAX PATH_MAX
#define NGROUPS_MAX 32
#define ARG_MAX 4096
#define CHILD_MAX 64

#define CHAR_MIN SCHAR_MIN
#define CHAR_MAX SCHAR_MAX
#define MB_LEN_MAX 4
#define PIPE_BUF 512
#define IOV_MAX 16
#define LOGIN_NAME_MAX 32
#define HOST_NAME_MAX 64

#endif
