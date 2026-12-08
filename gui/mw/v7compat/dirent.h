/* ReUnix V7 compatibility header for Microwindows. */
#ifndef V7COMPAT_DIRENT_H
#define V7COMPAT_DIRENT_H

#define NAME_MAX 14
#define DT_UNKNOWN 0
#define DT_DIR 4
#define DT_REG 8

struct dirent {
    unsigned short d_ino;
    char d_name[NAME_MAX + 1];
    unsigned char d_type;
};

typedef struct dirent dirent;

typedef struct {
    int fd;
    char path[1024];
    dirent entry;
} DIR;

DIR *opendir(const char *path);
dirent *readdir(DIR *directory);
int closedir(DIR *directory);
int alphasort(const dirent **left, const dirent **right);
int scandir(const char *path, dirent ***name_list,
            int (*filter)(const dirent *entry),
            int (*compare)(const dirent **left, const dirent **right));

#endif
