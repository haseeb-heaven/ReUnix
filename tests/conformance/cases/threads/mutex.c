/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <pthread.h>

int main(void)
{
    pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
    pthread_mutex_t m2;

    CONF_CHECK(pthread_mutex_lock(&m) == 0, "lock initializer mutex");
    CONF_CHECK(pthread_mutex_unlock(&m) == 0, "unlock initializer mutex");
    CONF_CHECK(pthread_mutex_init(&m2, NULL) == 0, "pthread_mutex_init");
    CONF_CHECK(pthread_mutex_lock(&m2) == 0, "lock init mutex");
    CONF_CHECK(pthread_mutex_unlock(&m2) == 0, "unlock init mutex");
    CONF_CHECK(pthread_mutex_destroy(&m2) == 0, "pthread_mutex_destroy");
    return conf_finish();
}
