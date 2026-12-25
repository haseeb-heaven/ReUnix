/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Standard POSIX/SVR4 wrapper library forwarding to native ReUnix syscalls
 * and userland runtime libraries for the IA-32 cross-compilation sysroot.
 */

#include "v7_sys.h"
#include "v7_dl.h"
#include "v7_pthread.h"

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <dirent.h>
#include <locale.h>
#include <langinfo.h>
#include <poll.h>
#include <dlfcn.h>
#include <pthread.h>
#include <signal.h>
#include <time.h>

int errno = 0;

static int sync_err(int ret)
{
    if (ret < 0)
        errno = v7_errno;
    return ret;
}

ssize_t read(int fd, void *buf, size_t count)
{
    return (ssize_t)sync_err(v7_read(fd, buf, count));
}

ssize_t write(int fd, const void *buf, size_t count)
{
    return (ssize_t)sync_err(v7_write(fd, buf, count));
}

int close(int fd)
{
    return sync_err(v7_close(fd));
}

off_t lseek(int fd, off_t offset, int whence)
{
    int32_t r = v7_lseek(fd, (int32_t)offset, whence);
    if (r < 0)
        errno = v7_errno;
    return (off_t)r;
}

int open(const char *pathname, int flags, ...)
{
    int acc = flags & O_ACCMODE;
    int fd;

    if (flags & O_CREAT) {
        mode_t mode = 0644;
        va_list ap;
        va_start(ap, flags);
        mode = (mode_t)va_arg(ap, unsigned int);
        va_end(ap);
        if (flags & O_EXCL) {
            fd = v7_open(pathname, acc);
            if (fd >= 0) {
                v7_close(fd);
                errno = EEXIST;
                return -1;
            }
        }
        fd = v7_open(pathname, acc);
        if (fd < 0)
            fd = v7_creat(pathname, (int)mode);
        if (fd >= 0 && acc != O_WRONLY) {
            v7_close(fd);
            fd = v7_open(pathname, acc);
        }
    } else {
        fd = v7_open(pathname, acc);
    }
    if (fd >= 0 && (flags & O_APPEND))
        v7_lseek(fd, 0, SEEK_END);
    return sync_err(fd);
}

int creat(const char *pathname, mode_t mode)
{
    return sync_err(v7_creat(pathname, (int)mode));
}

pid_t fork(void)
{
    return (pid_t)sync_err(v7_fork());
}

pid_t getpid(void)
{
    return (pid_t)v7_getpid();
}

uid_t getuid(void)
{
    return (uid_t)v7_getuid();
}

gid_t getgid(void)
{
    return (gid_t)v7_getgid();
}

int setuid(uid_t uid)
{
    return sync_err(v7_setuid((int)uid));
}

int setgid(gid_t gid)
{
    return sync_err(v7_setgid((int)gid));
}

int pipe(int pipefd[2])
{
    return sync_err(v7_pipe(pipefd));
}

int dup(int oldfd)
{
    return sync_err(v7_dup(oldfd));
}

int chdir(const char *path)
{
    return sync_err(v7_chdir(path));
}

int unlink(const char *pathname)
{
    return sync_err(v7_unlink(pathname));
}

int execve(const char *pathname, char *const argv[], char *const envp[])
{
    return sync_err(v7_execve(pathname, argv, envp));
}

void _exit(int status)
{
    v7_exit(status);
}

void *sbrk(int32_t increment)
{
    return v7_sbrk(increment);
}

pid_t wait(int *wstatus)
{
    return (pid_t)sync_err(v7_wait(wstatus));
}

pid_t waitpid(pid_t pid, int *wstatus, int options)
{
    (void)options;
    if (pid <= 0)
        return wait(wstatus);
    for (;;) {
        int st = 0;
        pid_t r = wait(&st);
        if (r < 0)
            return -1;
        if (r == pid) {
            if (wstatus != NULL)
                *wstatus = st;
            return r;
        }
    }
}

static void copy_stat(struct stat *dst, const struct v7_stat *src)
{
    memset(dst, 0, sizeof(*dst));
    dst->st_dev = (dev_t)src->st_dev;
    dst->st_ino = (ino_t)src->st_ino;
    dst->st_mode = (mode_t)src->st_mode;
    dst->st_nlink = (nlink_t)src->st_nlink;
    dst->st_uid = (uid_t)src->st_uid;
    dst->st_gid = (gid_t)src->st_gid;
    dst->st_rdev = (dev_t)src->st_rdev;
    dst->st_size = (off_t)src->st_size;
    dst->st_atime = (time_t)src->st_atime;
    dst->st_mtime = (time_t)src->st_mtime;
    dst->st_ctime = (time_t)src->st_ctime;
}

int stat(const char *path, struct stat *st)
{
    struct v7_stat vst;
    int r;

    if (st == NULL) {
        errno = EFAULT;
        return -1;
    }
    r = v7_stat(path, &vst);
    if (r < 0) {
        errno = v7_errno;
        return -1;
    }
    copy_stat(st, &vst);
    return 0;
}

int fstat(int fd, struct stat *st)
{
    struct v7_stat vst;
    int r;

    if (st == NULL) {
        errno = EFAULT;
        return -1;
    }
    r = v7_fstat(fd, &vst);
    if (r < 0) {
        errno = v7_errno;
        return -1;
    }
    copy_stat(st, &vst);
    return 0;
}

int chmod(const char *path, mode_t mode)
{
    return sync_err(v7_chmod(path, (int)mode));
}

int ioctl(int fd, unsigned long request, ...)
{
    void *arg = NULL;
    va_list ap;

    va_start(ap, request);
    arg = va_arg(ap, void *);
    va_end(ap);
    return sync_err(v7_ioctl(fd, (int)request, arg));
}

void *mmap(void *addr, size_t len, int prot, int flags, int fd, off_t offset)
{
    struct v7_mmap_req req;
    uint32_t res;

    req.addr = (uint32_t)addr;
    req.len = (uint32_t)len;
    req.prot = (int32_t)prot;
    req.flags = (int32_t)flags;
    req.fd = (int32_t)fd;
    req.offset = (int32_t)offset;
    res = v7_mmap_raw(&req);
    if (res == (uint32_t)-1) {
        errno = v7_errno;
        return MAP_FAILED;
    }
    return (void *)res;
}

int munmap(void *addr, size_t len)
{
    return sync_err(v7_munmap((uint32_t)addr, (uint32_t)len));
}

int mprotect(void *addr, size_t len, int prot)
{
    return sync_err(v7_mprotect((uint32_t)addr, (uint32_t)len, (int32_t)prot));
}

static void init_sock_req(struct v7_sock_req *req, int32_t op)
{
    memset(req, 0, sizeof(*req));
    req->op = op;
}

static int copy_sockaddr_path(struct v7_sock_req *req, const struct sockaddr *addr,
                              socklen_t addrlen)
{
    if (addr == NULL || addrlen < sizeof(sa_family_t))
        return 0;
    if (addr->sa_family == AF_INET) {
        const struct sockaddr_in *in;
        uint32_t ip_h;
        uint16_t port_h;
        if (addrlen < sizeof(struct sockaddr_in)) {
            errno = EINVAL;
            return -1;
        }
        in = (const struct sockaddr_in *)addr;
        ip_h = ntohl(in->sin_addr.s_addr);
        port_h = ntohs(in->sin_port);
        if (ip_h == INADDR_ANY || (ip_h >> 24) == 127) {
            snprintf(req->path, sizeof(req->path), "inet:%u",
                     (unsigned int)port_h);
        } else {
            snprintf(req->path, sizeof(req->path), "net:%u.%u.%u.%u:%u",
                     (unsigned int)((ip_h >> 24) & 0xff),
                     (unsigned int)((ip_h >> 16) & 0xff),
                     (unsigned int)((ip_h >> 8) & 0xff),
                     (unsigned int)(ip_h & 0xff),
                     (unsigned int)port_h);
        }
        return 0;
    }
    if (addr->sa_family == AF_UNIX && addrlen > sizeof(sa_family_t)) {
        const struct sockaddr_un *un = (const struct sockaddr_un *)addr;
        size_t max_copy = addrlen - sizeof(sa_family_t);
        size_t i;
        if (max_copy > sizeof(req->path) - 1U)
            max_copy = sizeof(req->path) - 1U;
        for (i = 0; i < max_copy && un->sun_path[i] != '\0'; i++)
            req->path[i] = un->sun_path[i];
        req->path[i] = '\0';
        return 0;
    }
    errno = EAFNOSUPPORT;
    return -1;
}

in_addr_t inet_addr(const char *cp)
{
    uint32_t octets[4];
    int idx = 0;
    uint32_t val = 0;
    int has_digit = 0;
    if (cp == NULL)
        return (in_addr_t)-1;
    while (*cp) {
        if (*cp >= '0' && *cp <= '9') {
            val = val * 10U + (uint32_t)(*cp - '0');
            if (val > 255U)
                return (in_addr_t)-1;
            has_digit = 1;
        } else if (*cp == '.') {
            if (!has_digit || idx >= 3)
                return (in_addr_t)-1;
            octets[idx++] = val;
            val = 0;
            has_digit = 0;
        } else {
            return (in_addr_t)-1;
        }
        cp++;
    }
    if (!has_digit || idx != 3)
        return (in_addr_t)-1;
    octets[3] = val;
    return htonl((octets[0] << 24) | (octets[1] << 16) | (octets[2] << 8) | octets[3]);
}

int socket(int domain, int type, int protocol)
{
    struct v7_sock_req req;
    init_sock_req(&req, V7_SOCKOP_SOCKET);
    req.a0 = domain;
    req.a1 = type;
    req.a2 = protocol;
    return sync_err(v7_socketcall(&req));
}

int socketpair(int domain, int type, int protocol, int sv[2])
{
    struct v7_sock_req req;
    int32_t fds[2] = { -1, -1 };
    int r;

    init_sock_req(&req, V7_SOCKOP_SOCKETPAIR);
    req.a0 = domain;
    req.a1 = type;
    req.a2 = protocol;
    req.out_fds = fds;
    r = sync_err(v7_socketcall(&req));
    if (r == 0 && sv != NULL) {
        sv[0] = fds[0];
        sv[1] = fds[1];
    }
    return r;
}

int bind(int sockfd, const struct sockaddr *addr, socklen_t addrlen)
{
    struct v7_sock_req req;
    init_sock_req(&req, V7_SOCKOP_BIND);
    req.a0 = sockfd;
    if (copy_sockaddr_path(&req, addr, addrlen) < 0)
        return -1;
    return sync_err(v7_socketcall(&req));
}

int listen(int sockfd, int backlog)
{
    struct v7_sock_req req;
    init_sock_req(&req, V7_SOCKOP_LISTEN);
    req.a0 = sockfd;
    req.a1 = backlog;
    return sync_err(v7_socketcall(&req));
}

int accept(int sockfd, struct sockaddr *addr, socklen_t *addrlen)
{
    struct v7_sock_req req;
    (void)addr;
    (void)addrlen;
    init_sock_req(&req, V7_SOCKOP_ACCEPT);
    req.a0 = sockfd;
    return sync_err(v7_socketcall(&req));
}

int connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen)
{
    struct v7_sock_req req;
    init_sock_req(&req, V7_SOCKOP_CONNECT);
    req.a0 = sockfd;
    if (copy_sockaddr_path(&req, addr, addrlen) < 0)
        return -1;
    return sync_err(v7_socketcall(&req));
}

ssize_t send(int sockfd, const void *buf, size_t len, int flags)
{
    struct v7_sock_req req;
    init_sock_req(&req, V7_SOCKOP_SEND);
    req.a0 = sockfd;
    req.a1 = (int32_t)len;
    req.a2 = flags;
    req.buf = (void *)buf;
    return (ssize_t)sync_err(v7_socketcall(&req));
}

ssize_t recv(int sockfd, void *buf, size_t len, int flags)
{
    struct v7_sock_req req;
    init_sock_req(&req, V7_SOCKOP_RECV);
    req.a0 = sockfd;
    req.a1 = (int32_t)len;
    req.a2 = flags;
    req.buf = buf;
    return (ssize_t)sync_err(v7_socketcall(&req));
}

ssize_t sendto(int sockfd, const void *buf, size_t len, int flags,
               const struct sockaddr *dest_addr, socklen_t addrlen)
{
    struct v7_sock_req req;
    init_sock_req(&req, V7_SOCKOP_SENDTO);
    req.a0 = sockfd;
    req.a1 = (int32_t)len;
    req.a2 = flags;
    req.buf = (void *)buf;
    if (copy_sockaddr_path(&req, dest_addr, addrlen) < 0)
        return -1;
    return (ssize_t)sync_err(v7_socketcall(&req));
}

ssize_t recvfrom(int sockfd, void *buf, size_t len, int flags,
                 struct sockaddr *src_addr, socklen_t *addrlen)
{
    struct v7_sock_req req;
    int r;

    init_sock_req(&req, V7_SOCKOP_RECVFROM);
    req.a0 = sockfd;
    req.a1 = (int32_t)len;
    req.a2 = flags;
    req.buf = buf;
    r = sync_err(v7_socketcall(&req));
    if (r >= 0 && src_addr != NULL && addrlen != NULL &&
        *addrlen >= sizeof(sa_family_t)) {
        if ((strncmp(req.path, "inet:", 5) == 0 ||
             strncmp(req.path, "net:", 4) == 0) &&
            *addrlen >= sizeof(struct sockaddr_in)) {
            struct sockaddr_in *in = (struct sockaddr_in *)src_addr;
            memset(in, 0, sizeof(*in));
            in->sin_family = AF_INET;
            if (strncmp(req.path, "net:", 4) == 0) {
                unsigned int parts[5] = { 0, 0, 0, 0, 0 };
                const char *p = req.path + 4;
                int idx = 0;
                int digits = 0;

                while (*p && idx < 5) {
                    if (*p >= '0' && *p <= '9') {
                        parts[idx] = parts[idx] * 10U + (unsigned int)(*p - '0');
                        digits = 1;
                    } else if (*p == '.' || *p == ':') {
                        if (!digits)
                            break;
                        idx++;
                        digits = 0;
                    } else {
                        break;
                    }
                    p++;
                }
                if (idx == 4 && digits) {
                    in->sin_addr.s_addr = htonl((parts[0] << 24) |
                        (parts[1] << 16) | (parts[2] << 8) | parts[3]);
                    in->sin_port = htons((uint16_t)parts[4]);
                } else {
                    in->sin_addr.s_addr = htonl(INADDR_LOOPBACK);
                }
            } else {
                in->sin_port = htons((uint16_t)atoi(req.path + 5));
                in->sin_addr.s_addr = htonl(INADDR_LOOPBACK);
            }
            *addrlen = sizeof(struct sockaddr_in);
        } else {
            struct sockaddr_un *un = (struct sockaddr_un *)src_addr;
            size_t i;
            un->sun_family = AF_UNIX;
            for (i = 0; i < sizeof(req.path) && i + sizeof(sa_family_t) < *addrlen; i++) {
                un->sun_path[i] = req.path[i];
                if (req.path[i] == '\0')
                    break;
            }
            *addrlen = (socklen_t)(sizeof(sa_family_t) + i + 1U);
        }
    }
    return (ssize_t)r;
}

int shutdown(int sockfd, int how)
{
    struct v7_sock_req req;
    init_sock_req(&req, V7_SOCKOP_SHUTDOWN);
    req.a0 = sockfd;
    req.a1 = how;
    return sync_err(v7_socketcall(&req));
}

int getsockopt(int sockfd, int level, int optname, void *optval, socklen_t *optlen)
{
    struct v7_sock_req req;
    struct v7_ucred vcred;
    int r;

    if (level != SOL_SOCKET || optname != SO_PEERCRED ||
        optval == NULL || optlen == NULL || *optlen < sizeof(struct ucred)) {
        errno = EINVAL;
        return -1;
    }
    init_sock_req(&req, V7_SOCKOP_GETPEERCRED);
    req.a0 = sockfd;
    req.buf = &vcred;
    r = sync_err(v7_socketcall(&req));
    if (r == 0) {
        struct ucred *uc = (struct ucred *)optval;
        uc->pid = vcred.pid;
        uc->uid = vcred.uid;
        uc->gid = vcred.gid;
        *optlen = sizeof(struct ucred);
    }
    return r;
}

int poll(struct pollfd *fds, nfds_t nfds, int timeout_ms)
{
    struct v7_pollfd kfds[32];
    nfds_t i;
    int r;

    if (nfds > 32U) {
        errno = EINVAL;
        return -1;
    }
    for (i = 0; i < nfds; i++) {
        kfds[i].fd = (int32_t)fds[i].fd;
        kfds[i].events = (int16_t)fds[i].events;
        kfds[i].revents = 0;
    }
    r = sync_err(v7_poll(kfds, (uint32_t)nfds, (int32_t)timeout_ms));
    if (r >= 0) {
        for (i = 0; i < nfds; i++)
            fds[i].revents = (short)kfds[i].revents;
    }
    return r;
}

static const char *last_dl_err = NULL;

void *dlopen(const char *filename, int flags)
{
    void *h;
    (void)flags;
    h = v7_dlopen(filename);
    last_dl_err = (h == NULL) ? "dlopen failed" : NULL;
    return h;
}

void *dlsym(void *handle, const char *symbol)
{
    void *sym = v7_dlsym(handle, symbol);
    last_dl_err = (sym == NULL) ? "symbol not found" : NULL;
    return sym;
}

int dlclose(void *handle)
{
    int r = v7_dlclose(handle);
    last_dl_err = (r != 0) ? "dlclose failed" : NULL;
    return r;
}

char *dlerror(void)
{
    const char *msg = last_dl_err;
    last_dl_err = NULL;
    return (char *)msg;
}

int pthread_mutex_init(pthread_mutex_t *mutex, const pthread_mutexattr_t *attr)
{
    (void)attr;
    if (mutex == NULL)
        return EINVAL;
    v7_mutex_init((v7_mutex_t *)mutex);
    return 0;
}

int pthread_mutex_destroy(pthread_mutex_t *mutex)
{
    (void)mutex;
    return 0;
}

int pthread_mutex_lock(pthread_mutex_t *mutex)
{
    if (mutex == NULL)
        return EINVAL;
    v7_mutex_lock((v7_mutex_t *)mutex);
    return 0;
}

int pthread_mutex_unlock(pthread_mutex_t *mutex)
{
    if (mutex == NULL)
        return EINVAL;
    v7_mutex_unlock((v7_mutex_t *)mutex);
    return 0;
}

int pthread_cond_init(pthread_cond_t *cond, const pthread_condattr_t *attr)
{
    (void)attr;
    if (cond == NULL)
        return EINVAL;
    v7_cond_init((v7_cond_t *)cond);
    return 0;
}

int pthread_cond_destroy(pthread_cond_t *cond)
{
    (void)cond;
    return 0;
}

int pthread_cond_wait(pthread_cond_t *cond, pthread_mutex_t *mutex)
{
    if (cond == NULL || mutex == NULL)
        return EINVAL;
    v7_cond_wait((v7_cond_t *)cond, (v7_mutex_t *)mutex);
    return 0;
}

int pthread_cond_signal(pthread_cond_t *cond)
{
    if (cond == NULL)
        return EINVAL;
    v7_cond_signal((v7_cond_t *)cond);
    return 0;
}

int pthread_cond_broadcast(pthread_cond_t *cond)
{
    if (cond == NULL)
        return EINVAL;
    v7_cond_broadcast((v7_cond_t *)cond);
    return 0;
}

static uint32_t next_pthread_key = 1U;

int pthread_key_create(pthread_key_t *key, void (*destructor)(void *))
{
    (void)destructor;
    if (key == NULL)
        return EINVAL;
    *key = next_pthread_key++;
    return 0;
}

int pthread_setspecific(pthread_key_t key, const void *value)
{
    return (v7_tls_set(key, (void *)value) == 0) ? 0 : EINVAL;
}

void *pthread_getspecific(pthread_key_t key)
{
    return v7_tls_get(key);
}

int kill(pid_t pid, int sig)
{
    return sync_err(v7_kill((int)pid, sig));
}

time_t time(time_t *tloc)
{
    int32_t t = v7_time(NULL);
    if (tloc != NULL)
        *tloc = (time_t)t;
    return (time_t)t;
}

int mkdir(const char *path, mode_t mode)
{
    return sync_err(v7_mknod(path, S_IFDIR | (int)mode, 0));
}

int access(const char *pathname, int mode)
{
    struct stat st;

    if (stat(pathname, &st) < 0)
        return -1;
    if (mode == F_OK)
        return 0;
    if ((mode & R_OK) != 0 && (st.st_mode & 0444) == 0)
        return -1;
    if ((mode & W_OK) != 0 && (st.st_mode & 0222) == 0)
        return -1;
    if ((mode & X_OK) != 0 && (st.st_mode & 0111) == 0)
        return -1;
    return 0;
}

int dup2(int oldfd, int newfd)
{
    int fd;
    if (oldfd == newfd)
        return newfd;
    v7_close(newfd);
    fd = v7_dup(oldfd);
    if (fd < 0)
        return sync_err(fd);
    if (fd != newfd) {
        v7_close(fd);
        return sync_err(-1);
    }
    return newfd;
}

int rename(const char *oldpath, const char *newpath)
{
    if (v7_link(oldpath, newpath) < 0)
        return -1;
    if (v7_unlink(oldpath) < 0)
        return -1;
    return 0;
}

/* ---- directory stream over V7 16-byte directory entries ---- */

struct __trueunix_dir {
    int fd;
    struct dirent entry;
};

DIR *opendir(const char *name)
{
    int fd;
    DIR *d;

    fd = v7_open(name, O_RDONLY);
    if (fd < 0)
        return NULL;
    d = (DIR *)calloc(1, sizeof(DIR));
    if (d == NULL) {
        v7_close(fd);
        return NULL;
    }
    d->fd = fd;
    return d;
}

struct dirent *readdir(DIR *dirp)
{
    struct v7_direct raw;
    int n;

    if (dirp == NULL)
        return NULL;
    while ((n = v7_read(dirp->fd, &raw, sizeof(raw))) == (int)sizeof(raw)) {
        if (raw.d_ino == 0)
            continue;
        dirp->entry.d_ino = raw.d_ino;
        memcpy(dirp->entry.d_name, raw.d_name, sizeof(raw.d_name));
        dirp->entry.d_name[sizeof(raw.d_name)] = '\0';
        return &dirp->entry;
    }
    return NULL;
}

int closedir(DIR *dirp)
{
    if (dirp == NULL)
        return -1;
    v7_close(dirp->fd);
    free(dirp);
    return 0;
}

/* ---- locale stubs ---- */

char *setlocale(int category, const char *locale)
{
    (void)category;
    (void)locale;
    return "C";
}

char *nl_langinfo(int item)
{
    (void)item;
    return "ANSI_X3.4-1968";
}

/* ---- civil time conversion ---- */

static void civil_from_days(long z, int *year, int *month, int *day)
{
    long era;
    unsigned doe, yoe, doy, mp, y;
    z += 719468;
    era = (z >= 0 ? z : z - 146096) / 146097;
    doe = (unsigned)(z - era * 146097);
    yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    y = (unsigned)yoe + (unsigned)era * 400U;
    doy = doe - (365U * yoe + yoe / 4U - yoe / 100U);
    mp = (5U * doy + 2U) / 153U;
    *day = (int)(doy - (153U * mp + 2U) / 5U + 1U);
    *month = (int)(mp < 10U ? mp + 3U : mp - 9U);
    *year = (int)(y + (*month <= 2));
}

struct tm *localtime(const time_t *timep)
{
    static struct tm out;
    long t = (long)*timep;
    long days = t / 86400L;
    long secs = t % 86400L;
    int y, m, d;

    if (secs < 0) {
        secs += 86400L;
        days--;
    }
    civil_from_days(days, &y, &m, &d);
    out.tm_hour = (int)(secs / 3600L);
    secs %= 3600L;
    out.tm_min = (int)(secs / 60L);
    out.tm_sec = (int)(secs % 60L);
    out.tm_year = y - 1900;
    out.tm_mon = m - 1;
    out.tm_mday = d;
    out.tm_wday = (int)((days + 4) % 7);
    if (out.tm_wday < 0)
        out.tm_wday += 7;
    out.tm_yday = 0;
    out.tm_isdst = 0;
    return &out;
}

struct tm *gmtime(const time_t *timep)
{
    return localtime(timep);
}

time_t mktime(struct tm *tm)
{
    long y = tm->tm_year + 1900L;
    int m = tm->tm_mon + 1;
    long era, yoe, doy, doe, days;

    if (m <= 2)
        y--;
    era = (y >= 0 ? y : y - 399) / 400;
    yoe = y - era * 400;
    doy = (153L * (m + (m > 2 ? -3 : 9)) + 2) / 5 + tm->tm_mday - 1;
    doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    days = era * 146097 + doe - 719468;
    return (time_t)(days * 86400L + tm->tm_hour * 3600L + tm->tm_min * 60L + tm->tm_sec);
}

int abs(int value)
{
    return value < 0 ? -value : value;
}

int alphasort(const struct dirent **a, const struct dirent **b)
{
    return strcmp((*a)->d_name, (*b)->d_name);
}

int scandir(const char *dirp, struct dirent ***namelist,
            int (*filter)(const struct dirent *),
            int (*compar)(const struct dirent **, const struct dirent **))
{
    DIR *dir;
    struct dirent *entry;
    struct dirent **list = NULL;
    int count = 0;
    int cap = 0;

    dir = opendir(dirp);
    if (dir == NULL)
        return -1;
    while ((entry = readdir(dir)) != NULL) {
        struct dirent *copy;
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;
        if (filter != NULL && !filter(entry))
            continue;
        if (count == cap) {
            struct dirent **grown;
            cap = cap == 0 ? 16 : cap * 2;
            grown = (struct dirent **)realloc(list, (size_t)cap * sizeof(*list));
            if (grown == NULL) {
                closedir(dir);
                return -1;
            }
            list = grown;
        }
        copy = (struct dirent *)malloc(sizeof(*copy));
        if (copy == NULL) {
            closedir(dir);
            return -1;
        }
        *copy = *entry;
        list[count++] = copy;
    }
    closedir(dir);
    if (compar != NULL && count > 1)
        qsort(list, (size_t)count, sizeof(*list),
              (int (*)(const void *, const void *))compar);
    *namelist = list;
    return count;
}
