/* ReUnix V7 compatibility header for Microwindows.
 * Assertions are compiled out in this freestanding build (NDEBUG
 * semantics); failures are handled by the surrounding code. */
#ifndef V7COMPAT_ASSERT_H
#define V7COMPAT_ASSERT_H

#define assert(expression) ((void)0)

#endif
