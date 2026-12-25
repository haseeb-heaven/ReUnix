/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <pthread.h>

int main(void)
{
    pthread_key_t key;
    int v1 = 11;
    int v2 = 22;

    CONF_CHECK(pthread_key_create(&key, NULL) == 0, "pthread_key_create");
    CONF_CHECK(pthread_setspecific(key, &v1) == 0, "pthread_setspecific");
    CONF_CHECK(pthread_getspecific(key) == &v1, "pthread_getspecific value 1");
    CONF_CHECK(pthread_setspecific(key, &v2) == 0, "pthread_setspecific overwrite");
    CONF_CHECK(pthread_getspecific(key) == &v2, "pthread_getspecific value 2");
    return conf_finish();
}
