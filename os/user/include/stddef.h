/* ReUnix project code; not part of original Research Unix V7. */

#ifndef REUNIX_USER_STDDEF_H
#define REUNIX_USER_STDDEF_H

typedef unsigned int size_t;
typedef int ssize_t;
typedef int ptrdiff_t;

#ifndef NULL
#define NULL ((void *)0)
#endif

#define offsetof(type, member) __builtin_offsetof(type, member)

#endif
