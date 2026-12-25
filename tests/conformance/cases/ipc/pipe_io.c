/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <sys/wait.h>

int main(void)
{
    int fds[2];
    char buf[8];
    int status = 0;
    pid_t pid;

    CONF_CHECK(pipe(fds) == 0, "pipe");
    pid = fork();
    if (pid == 0) {
        close(fds[0]);
        write(fds[1], "pipe", 4);
        close(fds[1]);
        _exit(0);
    }
    close(fds[1]);
    memset(buf, 0, sizeof(buf));
    CONF_CHECK(read(fds[0], buf, sizeof(buf)) == 4, "read pipe payload");
    CONF_CHECK(strcmp(buf, "pipe") == 0, "pipe payload matches");
    CONF_CHECK(read(fds[0], buf, 1) == 0, "pipe EOF after writer close");
    close(fds[0]);
    waitpid(pid, &status, 0);
    CONF_CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0, "writer exited 0");
    return conf_finish();
}
