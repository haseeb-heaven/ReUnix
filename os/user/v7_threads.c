/* ReUnix project code; not part of original Research Unix V7. */
/*
 * User-space cooperative thread layer for the ReUnix freestanding C11 libc.
 * Used on AT&T SVR4.2 (UnixWare 1.0) where the chain does not yet use LWP
 * syscalls, and on the V7 track.  Threads have their own malloc'd stacks and
 * switch contexts through setjmp/longjmp (os/user/setjmp_i386.S).  Lock and
 * condition waits yield to other runnable threads before touching futex/poll.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <setjmp.h>
#include <pthread.h>
#include "v7_pthread.h"

#define V7_THREAD_MAX 8
#define V7_THREAD_STACK (64U * 1024U)
#define V7_THREAD_TLS 16

enum v7_thread_state {
    V7_THREAD_UNUSED = 0,
    V7_THREAD_RUNNING = 1,
    V7_THREAD_RUNNABLE = 2,
    V7_THREAD_BLOCKED = 3,
    V7_THREAD_DONE = 4
};

struct v7_thread_slot {
    jmp_buf env;
    unsigned char *stack;
    size_t stack_size;
    void *(*fn)(void *);
    void *arg;
    void *ret;
    int state;
    int used;
    uint32_t id;
    void *tls[V7_THREAD_TLS];
};

static struct v7_thread_slot v7_threads[V7_THREAD_MAX];
static int v7_current = -1;
static int v7_thread_count = 0;

static void v7_thread_trampoline(void);

static void v7_thread_init_locked(void)
{
    if (v7_current >= 0)
        return;
    memset(&v7_threads[0], 0, sizeof(v7_threads[0]));
    v7_threads[0].used = 1;
    v7_threads[0].state = V7_THREAD_RUNNING;
    v7_threads[0].id = 1U;
    v7_current = 0;
    v7_thread_count = 1;
}

uint32_t v7_thread_self(void)
{
    v7_thread_init_locked();
    return v7_threads[v7_current].id;
}

int v7_thread_multi(void)
{
    v7_thread_init_locked();
    return v7_thread_count > 1;
}

void v7_thread_yield(void)
{
    int cur;
    int next = -1;
    int i;

    v7_thread_init_locked();
    cur = v7_current;
    if (v7_thread_count <= 1)
        return;

    if (setjmp(v7_threads[cur].env) != 0)
        return;

    for (i = 1; i < V7_THREAD_MAX; i++) {
        int j = (cur + i) % V7_THREAD_MAX;
        if (v7_threads[j].used && v7_threads[j].state == V7_THREAD_RUNNABLE) {
            next = j;
            break;
        }
    }
    if (next < 0) {
        /* No other runnable thread: if we are still runnable continue. */
        if (v7_threads[cur].state == V7_THREAD_RUNNABLE) {
            v7_threads[cur].state = V7_THREAD_RUNNING;
            return;
        }
        if (v7_threads[cur].state == V7_THREAD_DONE) {
            /* Only blocked/done threads remain; idle with poll on the main loop. */
            return;
        }
        return;
    }
    if (v7_threads[cur].state == V7_THREAD_RUNNING)
        v7_threads[cur].state = V7_THREAD_RUNNABLE;
    v7_current = next;
    v7_threads[next].state = V7_THREAD_RUNNING;
    longjmp(v7_threads[next].env, 1);
}

void v7_thread_yield_if_multi(void)
{
    if (v7_thread_multi())
        v7_thread_yield();
}

int v7_thread_create(uint32_t *thread, void *(*start)(void *), void *arg)
{
    int i;

    v7_thread_init_locked();
    if (thread == NULL || start == NULL)
        return EINVAL;
    for (i = 1; i < V7_THREAD_MAX; i++) {
        if (!v7_threads[i].used)
            break;
    }
    if (i >= V7_THREAD_MAX)
        return EAGAIN;

    memset(&v7_threads[i], 0, sizeof(v7_threads[i]));
    v7_threads[i].stack = (unsigned char *)malloc(V7_THREAD_STACK);
    if (v7_threads[i].stack == NULL)
        return ENOMEM;
    v7_threads[i].stack_size = V7_THREAD_STACK;
    v7_threads[i].fn = start;
    v7_threads[i].arg = arg;
    v7_threads[i].used = 1;
    v7_threads[i].state = V7_THREAD_RUNNABLE;
    v7_threads[i].id = (uint32_t)i + 1U;

    {
        uintptr_t top = (uintptr_t)(v7_threads[i].stack + V7_THREAD_STACK);
        top &= ~(uintptr_t)15U;
        memset(v7_threads[i].env, 0, sizeof(v7_threads[i].env));
        v7_threads[i].env[4] = (int)(top - 16U);
        v7_threads[i].env[5] = (int)(uintptr_t)&v7_thread_trampoline;
    }
    v7_thread_count++;
    *thread = v7_threads[i].id;
    return 0;
}

static void v7_thread_trampoline(void)
{
    struct v7_thread_slot *t = &v7_threads[v7_current];

    t->ret = t->fn(t->arg);
    t->state = V7_THREAD_DONE;
    for (;;)
        v7_thread_yield();
}

int v7_thread_join(uint32_t thread, void **result)
{
    int i;

    v7_thread_init_locked();
    for (i = 1; i < V7_THREAD_MAX; i++) {
        if (v7_threads[i].used && v7_threads[i].id == thread)
            break;
    }
    if (i >= V7_THREAD_MAX)
        return ESRCH;
    while (v7_threads[i].state != V7_THREAD_DONE && v7_threads[i].used) {
        if (v7_current == i)
            return EDEADLK;
        v7_thread_yield();
    }
    if (result != NULL)
        *result = v7_threads[i].ret;
    free(v7_threads[i].stack);
    v7_threads[i].stack = NULL;
    v7_threads[i].used = 0;
    v7_threads[i].state = V7_THREAD_UNUSED;
    if (v7_thread_count > 0)
        v7_thread_count--;
    return 0;
}

void v7_thread_exit(void *result)
{
    int i;

    v7_thread_init_locked();
    i = v7_current;
    v7_threads[i].ret = result;
    v7_threads[i].state = V7_THREAD_DONE;
    for (;;)
        v7_thread_yield();
}

int v7_thread_set_blocked(void)
{
    v7_thread_init_locked();
    if (v7_threads[v7_current].state == V7_THREAD_RUNNING)
        v7_threads[v7_current].state = V7_THREAD_BLOCKED;
    return v7_current;
}

int v7_thread_set_runnable(int index)
{
    if (index < 0 || index >= V7_THREAD_MAX)
        return -1;
    if (v7_threads[index].used && v7_threads[index].state == V7_THREAD_BLOCKED)
        v7_threads[index].state = V7_THREAD_RUNNABLE;
    return 0;
}

int v7_thread_tls_set(uint32_t key, void *value)
{
    v7_thread_init_locked();
    if (key >= V7_THREAD_TLS)
        return -1;
    v7_threads[v7_current].tls[key] = value;
    return 0;
}

void *v7_thread_tls_get(uint32_t key)
{
    v7_thread_init_locked();
    if (key >= V7_THREAD_TLS)
        return NULL;
    return v7_threads[v7_current].tls[key];
}
