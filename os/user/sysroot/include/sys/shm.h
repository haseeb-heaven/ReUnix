/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_SYS_SHM_H
#define _TRUEUNIX_SYS_SHM_H

#include <sys/ipc.h>

#define SHM_RDONLY 010000
#define SHM_RND    020000

struct shmid_ds {
    int shm_perm;
    int shm_segsz;
    int shm_nattch;
    int shm_cpid;
    int shm_lpid;
    int shm_atime;
    int shm_dtime;
    int shm_ctime;
    int shm_pad[3];
};

int shmget(key_t key, size_t size, int shmflg);
void *shmat(int shmid, const void *shmaddr, int shmflg);
int shmdt(const void *shmaddr);
int shmctl(int shmid, int cmd, struct shmid_ds *buf);

#endif
