/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <pthread.h>
#include <sys/mman.h>
#include <sys/wait.h>

struct shared_state {
    pthread_mutex_t m;
    pthread_cond_t c;
    int ready;
};

int main(void)
{
    struct shared_state *s;
    int status = 0;
    pid_t pid;

    s = (struct shared_state *)mmap(0, 4096, PROT_READ | PROT_WRITE,
                                    MAP_SHARED | MAP_ANON, -1, 0);
    CONF_CHECK(s != MAP_FAILED, "mmap shared mutex/cond");
    if (s == MAP_FAILED)
        return conf_finish();
    pthread_mutex_init(&s->m, NULL);
    pthread_cond_init(&s->c, NULL);
    s->ready = 0;
    pid = fork();
    if (pid == 0) {
        pthread_mutex_lock(&s->m);
        s->ready = 1;
        pthread_cond_signal(&s->c);
        pthread_mutex_unlock(&s->m);
        _exit(0);
    }
    pthread_mutex_lock(&s->m);
    while (!s->ready)
        pthread_cond_wait(&s->c, &s->m);
    pthread_mutex_unlock(&s->m);
    waitpid(pid, &status, 0);
    CONF_CHECK(s->ready == 1, "condvar wake-up observed");
    CONF_CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0, "child exit 0");
    pthread_cond_destroy(&s->c);
    pthread_mutex_destroy(&s->m);
    munmap(s, 4096);
    return conf_finish();
}
