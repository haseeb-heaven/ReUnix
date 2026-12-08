/* ReUnix V7 compatibility header for Microwindows. */
#ifndef V7COMPAT_SYS_STAT_H
#define V7COMPAT_SYS_STAT_H

#include <stdint.h>
#include <sys/types.h>
#include <v7_sys.h>

struct stat {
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

#define S_IFMT 0170000
#define S_IFDIR 0040000
#define S_IFCHR 0020000
#define S_IFBLK 0060000
#define S_IFREG 0100000
#define S_ISDIR(mode) (((mode) & S_IFMT) == S_IFDIR)
#define S_ISREG(mode) (((mode) & S_IFMT) == S_IFREG)
#define S_ISCHR(mode) (((mode) & S_IFMT) == S_IFCHR)

int stat(const char *path, struct stat *buffer);
int fstat(int fd, struct stat *buffer);

#endif
