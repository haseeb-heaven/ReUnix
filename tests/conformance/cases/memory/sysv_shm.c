/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <sys/ipc.h>
#include <sys/shm.h>

int main(void)
{
    int id = shmget(IPC_PRIVATE, 4096, IPC_CREAT | 0600);
    CONF_CHECK(id >= 0, "shmget");
    if (id >= 0)
        shmctl(id, IPC_RMID, NULL);
    return conf_finish();
}
