/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <pthread.h>

int main(void)
{
    pthread_rwlock_t lock;
    CONF_CHECK(pthread_rwlock_init(&lock, NULL) == 0, "pthread_rwlock_init");
    CONF_CHECK(pthread_rwlock_rdlock(&lock) == 0, "pthread_rwlock_rdlock");
    CONF_CHECK(pthread_rwlock_unlock(&lock) == 0, "pthread_rwlock_unlock");
    CONF_CHECK(pthread_rwlock_wrlock(&lock) == 0, "pthread_rwlock_wrlock");
    CONF_CHECK(pthread_rwlock_unlock(&lock) == 0, "pthread_rwlock_unlock wr");
    pthread_rwlock_destroy(&lock);
    return conf_finish();
}
