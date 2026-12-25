/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <pthread.h>

static void *worker(void *arg)
{
    return arg;
}

int main(void)
{
    pthread_t t;
    void *ret = NULL;

    CONF_CHECK(pthread_create(&t, NULL, worker, (void *)42) == 0, "pthread_create");
    CONF_CHECK(pthread_join(t, &ret) == 0, "pthread_join");
    CONF_CHECK(ret == (void *)42, "thread return value");
    return conf_finish();
}
