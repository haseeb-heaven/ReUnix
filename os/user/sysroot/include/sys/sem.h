/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_SYS_SEM_H
#define _TRUEUNIX_SYS_SEM_H

#include <sys/ipc.h>

#define GETPID  11
#define GETVAL  12
#define GETALL  13
#define GETNCNT 14
#define GETZCNT 15
#define SETVAL  16
#define SETALL  17

struct sembuf {
    unsigned short sem_num;
    short sem_op;
    short sem_flg;
};

struct semid_ds {
    int sem_perm;
    int sem_nsems;
    int sem_otime;
    int sem_ctime;
};

int semget(key_t key, int nsems, int semflg);
int semop(int semid, struct sembuf *sops, size_t nsops);
int semctl(int semid, int semnum, int cmd, ...);

#endif
