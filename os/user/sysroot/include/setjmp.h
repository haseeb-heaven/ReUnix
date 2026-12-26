/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _REUNIX_SETJMP_H
#define _REUNIX_SETJMP_H

typedef int jmp_buf[6];

int setjmp(jmp_buf env);
void longjmp(jmp_buf env, int val);

#define _setjmp setjmp
#define _longjmp longjmp

typedef int sigjmp_buf[6];
#define sigsetjmp(env, savemask) setjmp(env)
#define siglongjmp(env, val) longjmp(env, val)

#endif
