/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <sys/types.h>

int main(void)
{
    pid_t p = getpgrp();
    pid_t s = setsid();
    CONF_CHECK(p >= 0, "getpgrp");
    CONF_CHECK(s >= 0, "setsid");
    return conf_finish();
}
