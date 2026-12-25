/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_SYS_MSG_H
#define _TRUEUNIX_SYS_MSG_H

#include <sys/ipc.h>

#define MSG_NOERROR 04000

struct msqid_ds {
    int msg_perm;
    int msg_qnum;
    int msg_cbytes;
    int msg_qbytes;
    int msg_lspid;
    int msg_lrpid;
    int msg_stime;
    int msg_rtime;
    int msg_ctime;
};

int msgget(key_t key, int msgflg);
int msgsnd(int msqid, const void *msgp, size_t msgsz, int msgflg);
ssize_t msgrcv(int msqid, void *msgp, size_t msgsz, long msgtyp, int msgflg);
int msgctl(int msqid, int cmd, struct msqid_ds *buf);

#endif
