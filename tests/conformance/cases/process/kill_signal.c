/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <signal.h>
#include <sys/wait.h>

int main(void)
{
    int status = 0;
    pid_t pid;
    pid_t r;

    pid = fork();
    if (pid == 0) {
        kill(getpid(), SIGTERM);
        for (;;) { }
    }
    CONF_CHECK(pid > 0, "fork child");
    r = waitpid(pid, &status, 0);
    CONF_CHECK(r == pid, "waitpid reaps signaled child");
    CONF_CHECK(WIFSIGNALED(status), "child terminated by signal");
    CONF_CHECK(WTERMSIG(status) == SIGTERM, "signal is SIGTERM");

    errno = 0;
    r = kill(999999, 0);
    CONF_CHECK(r == -1 && errno == ESRCH, "kill invalid pid -> ESRCH");
    return conf_finish();
}
