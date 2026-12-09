/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_PTHREAD_H
#define _TRUEUNIX_PTHREAD_H

#include <stdint.h>

typedef struct {
    uint32_t state;
} pthread_mutex_t;

typedef struct {
    int flags;
} pthread_mutexattr_t;

typedef struct {
    uint32_t seq;
} pthread_cond_t;

typedef struct {
    int flags;
} pthread_condattr_t;

typedef uint32_t pthread_key_t;

#define PTHREAD_MUTEX_INITIALIZER { 0U }
#define PTHREAD_COND_INITIALIZER  { 0U }

int pthread_mutex_init(pthread_mutex_t *mutex, const pthread_mutexattr_t *attr);
int pthread_mutex_destroy(pthread_mutex_t *mutex);
int pthread_mutex_lock(pthread_mutex_t *mutex);
int pthread_mutex_unlock(pthread_mutex_t *mutex);

int pthread_cond_init(pthread_cond_t *cond, const pthread_condattr_t *attr);
int pthread_cond_destroy(pthread_cond_t *cond);
int pthread_cond_wait(pthread_cond_t *cond, pthread_mutex_t *mutex);
int pthread_cond_signal(pthread_cond_t *cond);
int pthread_cond_broadcast(pthread_cond_t *cond);

int pthread_key_create(pthread_key_t *key, void (*destructor)(void *));
int pthread_setspecific(pthread_key_t key, const void *value);
void *pthread_getspecific(pthread_key_t key);

#endif
