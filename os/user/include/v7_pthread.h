/* ReUnix project code; not part of original Research Unix V7. */
#ifndef REUNIX_V7_PTHREAD_H
#define REUNIX_V7_PTHREAD_H

#include <stdint.h>

typedef struct {
    uint32_t state;
} v7_mutex_t;

typedef struct {
    uint32_t seq;
} v7_cond_t;

void v7_mutex_init(v7_mutex_t *m);
void v7_mutex_lock(v7_mutex_t *m);
void v7_mutex_unlock(v7_mutex_t *m);

void v7_cond_init(v7_cond_t *c);
void v7_cond_wait(v7_cond_t *c, v7_mutex_t *m);
void v7_cond_signal(v7_cond_t *c);
void v7_cond_broadcast(v7_cond_t *c);

int v7_tls_set(uint32_t key, void *val);
void *v7_tls_get(uint32_t key);

#endif
