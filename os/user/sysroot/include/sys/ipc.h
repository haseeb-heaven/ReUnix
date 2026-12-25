/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_SYS_IPC_H
#define _TRUEUNIX_SYS_IPC_H

#include <sys/types.h>

#define IPC_PRIVATE 0
#define IPC_CREAT   01000
#define IPC_EXCL    02000
#define IPC_NOWAIT  04000
#define IPC_RMID    0
#define IPC_SET     1
#define IPC_STAT    2

#define IPC_GETVAL  12
#define IPC_SETVAL  16

#endif
