/* ReUnix V7 compatibility prelude, force-included for Microwindows. */
#ifndef V7COMPAT_PRELUDE_H
#define V7COMPAT_PRELUDE_H

#include <strings.h>

#ifndef alloca
#define alloca(size) __builtin_alloca(size)
#endif

#endif
