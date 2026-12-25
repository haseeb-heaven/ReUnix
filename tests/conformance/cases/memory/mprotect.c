/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <signal.h>
#include <sys/mman.h>
#include <sys/wait.h>

int main(void)
{
    char *p;
    int status = 0;
    pid_t pid;

    p = (char *)mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    CONF_CHECK(p != MAP_FAILED, "mmap page");
    if (p == MAP_FAILED)
        return conf_finish();
    CONF_CHECK(mprotect(p, 4096, PROT_READ) == 0, "mprotect PROT_READ");
    pid = fork();
    if (pid == 0) {
        p[0] = 'x';
        _exit(0);
    }
    waitpid(pid, &status, 0);
    CONF_CHECK(WIFSIGNALED(status) && WTERMSIG(status) == SIGSEGV,
               "write to PROT_READ page raises SIGSEGV");
    munmap(p, 4096);
    return conf_finish();
}
