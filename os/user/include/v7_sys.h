/* ReUnix project code; not part of original Research Unix V7. */

#ifndef REUNIX_USER_V7_SYS_H
#define REUNIX_USER_V7_SYS_H

#include <stddef.h>
#include <stdint.h>

#define V7_O_RDONLY 0
#define V7_O_WRONLY 1
#define V7_O_RDWR 2

#define V7_S_IFMT 0170000U
#define V7_S_IFDIR 0040000U
#define V7_S_IFCHR 0020000U
#define V7_S_IFBLK 0060000U
#define V7_S_IFREG 0100000U

/* Exact layout of V7/x86 kernel struct stat (kernel/h/stat.h). */
struct v7_stat {
    int16_t st_dev;
    uint16_t st_ino;
    uint16_t st_mode;
    int16_t st_nlink;
    int16_t st_uid;
    int16_t st_gid;
    int16_t st_rdev;
    int32_t st_size;
    int32_t st_atime;
    int32_t st_mtime;
    int32_t st_ctime;
};

/* Exact 16-byte V7 directory entry (kernel/h/dir.h). */
struct v7_direct {
    uint16_t d_ino;
    char d_name[14];
};

extern int v7_errno;
extern char **environ;

void v7_exit(int status);
int v7_fork(void);
int v7_read(int fd, void *buffer, size_t count);
int v7_write(int fd, const void *buffer, size_t count);
int v7_open(const char *path, int mode);
int v7_close(int fd);
int v7_wait(int *status);
int v7_creat(const char *path, int mode);
int v7_link(const char *oldpath, const char *newpath);
int v7_unlink(const char *path);
int v7_chdir(const char *path);
int32_t v7_time(int32_t *tloc);
int v7_mknod(const char *path, int mode, int dev);
int v7_chmod(const char *path, int mode);
int v7_chown(const char *path, int uid, int gid);
int v7_brk(void *addr);
void *v7_sbrk(int32_t increment);
int v7_stat(const char *path, struct v7_stat *st);
int32_t v7_lseek(int fd, int32_t offset, int whence);
int v7_getpid(void);
int v7_setuid(int uid);
int v7_setgid(int gid);
int v7_getuid(void);
int v7_getgid(void);
int v7_fstat(int fd, struct v7_stat *st);
int v7_kill(int pid, int sig);
int v7_dup(int fd);
int v7_mount(const char *special, const char *directory, int readonly);
int v7_umount(const char *special);
int v7_pipe(int fds[2]);
int v7_ioctl(int fd, int request, void *arg);
int v7_execve(const char *path, char *const argv[], char *const envp[]);
int v7_setprio(int pid, int nice_value);

#define V7_PROT_NONE   0
#define V7_PROT_READ   1
#define V7_PROT_WRITE  2
#define V7_PROT_EXEC   4

#define V7_MAP_SHARED  0x01
#define V7_MAP_PRIVATE 0x02
#define V7_MAP_FIXED   0x10
#define V7_MAP_ANON    0x20

struct v7_mmap_req {
    uint32_t addr;
    uint32_t len;
    int32_t  prot;
    int32_t  flags;
    int32_t  fd;
    int32_t  offset;
};

uint32_t v7_mmap_raw(const struct v7_mmap_req *req);
int v7_munmap(uint32_t addr, uint32_t len);
int v7_mprotect(uint32_t addr, uint32_t len, int32_t prot);

#endif
