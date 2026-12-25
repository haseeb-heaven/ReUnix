/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <fcntl.h>
#include <sys/wait.h>

int main(void)
{
    int fd;
    int status = 0;
    pid_t pid;
    char buf[8];

    unlink("/tmp/conf_inherit");
    fd = open("/tmp/conf_inherit", O_CREAT | O_RDWR, 0644);
    CONF_CHECK(fd >= 0, "open temp file");
    if (fd < 0)
        return conf_finish();
    pid = fork();
    if (pid == 0) {
        ssize_t n = write(fd, "child", 5);
        _exit(n == 5 ? 0 : 1);
    }
    waitpid(pid, &status, 0);
    CONF_CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0, "child wrote inherited fd");
    lseek(fd, 0, SEEK_SET);
    memset(buf, 0, sizeof(buf));
    CONF_CHECK(read(fd, buf, 5) == 5 && strcmp(buf, "child") == 0,
               "parent reads child data");
    close(fd);
    unlink("/tmp/conf_inherit");
    return conf_finish();
}
