/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <stdlib.h>
#include <sys/wait.h>

int main(void)
{
    const char *path;
    int status = 0;
    pid_t pid;

    path = getenv("PATH");
    CONF_CHECK(path != NULL && strstr(path, "/bin") != NULL, "getenv finds PATH");
    CONF_CHECK(getenv("REUNIX_CONF_ABSENT_XYZ") == NULL, "getenv absent returns NULL");

    pid = fork();
    if (pid == 0) {
        char *argv[] = { (char *)"sh", (char *)"-c",
                         (char *)"test \"$CONF_MARK\" = yes", (char *)0 };
        char *envp[] = { (char *)"PATH=/bin:/usr/bin",
                         (char *)"CONF_MARK=yes", (char *)0 };
        execve("/bin/sh", argv, envp);
        _exit(125);
    }
    waitpid(pid, &status, 0);
    CONF_CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0,
               "execve passes envp to child");
    return conf_finish();
}
