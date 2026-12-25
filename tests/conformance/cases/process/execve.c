/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <sys/wait.h>

int main(void)
{
    int status = 0;
    pid_t pid;
    char *argv[] = { (char *)"sh", (char *)"-c", (char *)"exit 7", (char *)0 };
    char *envp[] = { (char *)"PATH=/bin:/usr/bin", (char *)0 };

    pid = fork();
    if (pid == 0) {
        execve("/bin/sh", argv, envp);
        _exit(127);
    }
    CONF_CHECK(pid > 0, "fork before execve");
    waitpid(pid, &status, 0);
    CONF_CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 7,
               "execve /bin/sh -c 'exit 7' -> status 7");
    return conf_finish();
}
