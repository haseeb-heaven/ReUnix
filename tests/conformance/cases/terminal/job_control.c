/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <termios.h>
#include <sys/wait.h>

int main(void)
{
    pid_t pg = getpgrp();
    CONF_CHECK(tcsetpgrp(0, pg) == 0, "tcsetpgrp");
    CONF_CHECK(tcgetpgrp(0) == pg, "tcgetpgrp");
    return conf_finish();
}
