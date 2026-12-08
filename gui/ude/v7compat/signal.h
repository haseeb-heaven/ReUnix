/* ReUnix V7 compatibility header for Microwindows. */
#ifndef V7COMPAT_SIGNAL_H
#define V7COMPAT_SIGNAL_H

typedef void (*sighandler_t)(int);

#define SIGINT 2
#define SIGQUIT 3
#define SIGPIPE 13
#define SIGTERM 15
#define SIG_DFL ((sighandler_t)0)
#define SIG_IGN ((sighandler_t)1)

sighandler_t signal(int number, sighandler_t handler);

#endif
