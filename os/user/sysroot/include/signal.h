/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_SIGNAL_H
#define _TRUEUNIX_SIGNAL_H

#include <sys/types.h>

#define SIGHUP  1
#define SIGINT  2
#define SIGQUIT 3
#define SIGILL  4
#define SIGKILL 9
#define SIGSEGV 11
#define SIGPIPE 13
#define SIGALRM 14
#define SIGTERM 15

int kill(pid_t pid, int sig);

#endif
