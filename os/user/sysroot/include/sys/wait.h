/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_SYS_WAIT_H
#define _TRUEUNIX_SYS_WAIT_H

#include <sys/types.h>

#define WIFEXITED(s)   (((s) & 0x7f) == 0)
#define WEXITSTATUS(s) (((s) >> 8) & 0xff)
#define WIFSIGNALED(s) (((s) & 0x7f) != 0)
#define WTERMSIG(s)    ((s) & 0x7f)

pid_t wait(int *wstatus);
pid_t waitpid(pid_t pid, int *wstatus, int options);

#define WNOHANG 1
#define WUNTRACED 2
#define WIFSTOPPED(s) 0
#define WSTOPSIG(s) 0
#define WCOREDUMP(s) 0
#endif
