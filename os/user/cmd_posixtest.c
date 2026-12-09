/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Pure standard POSIX C11 verification test compiled exclusively against
 * build-x86/sysroot/usr/include and sysroot/usr/lib archives.
 */

#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

typedef int (*utest_add_fn)(int, int);

static void fail(const char *msg)
{
    write(STDERR_FILENO, msg, strlen(msg));
    write(STDERR_FILENO, "\n", 1);
    _exit(1);
}

int main(void)
{
    void *page;
    int sv[2];
    struct pollfd pfd;
    char ch = 0;
    pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;
    void *h;
    utest_add_fn add_fn;

    page = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (page == MAP_FAILED)
        fail("FAIL posixtest mmap");
    strcpy((char *)page, "POSIX_MMAP");
    if (strcmp((char *)page, "POSIX_MMAP") != 0)
        fail("FAIL posixtest mmap data");
    if (munmap(page, 4096) != 0)
        fail("FAIL posixtest munmap");

    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) != 0)
        fail("FAIL posixtest socketpair");
    if (write(sv[0], "P", 1) != 1)
        fail("FAIL posixtest socket write");
    pfd.fd = sv[1];
    pfd.events = POLLIN;
    pfd.revents = 0;
    if (poll(&pfd, 1, 100) != 1 || (pfd.revents & POLLIN) == 0)
        fail("FAIL posixtest poll");
    if (read(sv[1], &ch, 1) != 1 || ch != 'P')
        fail("FAIL posixtest socket read");
    close(sv[0]);
    close(sv[1]);

    if (pthread_mutex_lock(&mtx) != 0)
        fail("FAIL posixtest pthread_mutex_lock");
    if (pthread_mutex_unlock(&mtx) != 0)
        fail("FAIL posixtest pthread_mutex_unlock");

    h = dlopen("/usr/lib/libutest.so", RTLD_NOW);
    if (h == NULL)
        fail("FAIL posixtest dlopen");
    add_fn = (utest_add_fn)dlsym(h, "utest_add");
    if (add_fn == NULL || add_fn(17, 25) != 42)
        fail("FAIL posixtest dlsym");
    if (dlclose(h) != 0)
        fail("FAIL posixtest dlclose");

    printf("REUNIX_SYSROOT_POSIX_OK\n");
    return 0;
}
