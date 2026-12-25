/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/msg.h>
#include <ulimit.h>
#include <sys/resource.h>

int main(void)
{
    struct rlimit rl;
    CONF_CHECK(getrlimit(RLIMIT_NOFILE, &rl) == 0, "getrlimit");
    CONF_CHECK(ulimit(UL_GETMAXBRK) >= 0, "ulimit");
    return conf_finish();
}
