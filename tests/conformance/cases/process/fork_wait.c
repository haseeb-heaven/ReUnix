/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <sys/wait.h>

int main(void)
{
    int status = 0;
    pid_t pid;
    pid_t r;

    pid = fork();
    CONF_CHECK(pid >= 0, "fork returns pid");
    if (pid == 0) {
        _exit(42);
    }
    CONF_CHECK(pid > 0, "child pid positive");
    CONF_CHECK(getpid() != pid, "getpid differs from child");
    r = waitpid(pid, &status, 0);
    CONF_CHECK(r == pid, "waitpid reaps child");
    CONF_CHECK(WIFEXITED(status), "WIFEXITED true");
    CONF_CHECK(WEXITSTATUS(status) == 42, "exit status 42");

    r = waitpid(pid, &status, 0);
    CONF_CHECK(r == -1 && errno == ECHILD, "second waitpid returns ECHILD");

    pid = fork();
    if (pid == 0) {
        _exit(7);
    }
    r = wait(&status);
    CONF_CHECK(r == pid && WIFEXITED(status) && WEXITSTATUS(status) == 7,
               "wait returns child status 7");
    return conf_finish();
}
