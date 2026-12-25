/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <sys/mman.h>
#include <sys/wait.h>

int main(void)
{
    int *p;
    int status = 0;
    pid_t pid;

    p = (int *)mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
    CONF_CHECK(p != MAP_FAILED, "mmap MAP_SHARED|MAP_ANON");
    if (p == MAP_FAILED)
        return conf_finish();
    *p = 1234;
    pid = fork();
    if (pid == 0) {
        *p = 5678;
        _exit(0);
    }
    waitpid(pid, &status, 0);
    CONF_CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0, "child exit");
    CONF_CHECK(*p == 5678, "MAP_SHARED write visible in parent");
    munmap(p, 4096);
    return conf_finish();
}
