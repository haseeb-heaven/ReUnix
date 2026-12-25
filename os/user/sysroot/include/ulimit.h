/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_ULIMIT_H
#define _TRUEUNIX_ULIMIT_H

#define UL_GETFSIZE 1
#define UL_SETFSIZE 2
#define UL_GETMAXBRK 3

long ulimit(int cmd, ...);

#endif
