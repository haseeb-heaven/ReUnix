/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/sem.h>

int main(void)
{
    int q = msgget(IPC_PRIVATE, IPC_CREAT | 0600);
    int s = semget(IPC_PRIVATE, 1, IPC_CREAT | 0600);
    CONF_CHECK(q >= 0, "msgget");
    CONF_CHECK(s >= 0, "semget");
    if (q >= 0)
        msgctl(q, IPC_RMID, NULL);
    if (s >= 0)
        semctl(s, 0, IPC_RMID);
    return conf_finish();
}
