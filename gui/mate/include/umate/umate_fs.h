/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#ifndef UMATE_FS_H
#define UMATE_FS_H

#include <stdbool.h>
#include <stdint.h>

#define UMATE_PATH_MAX 128
#define UMATE_FS_MAX_ENTRIES 96

typedef struct umate_dir_entry {
    char name[16];
    uint32_t size;
    uint16_t mode;
    bool is_dir;
} umate_dir_entry;

const char *umate_fs_cwd(void);
bool umate_fs_chdir(const char *path);
void umate_fs_resolve(char *out, int cap, const char *path);
void umate_fs_join(char *out, int cap, const char *dir, const char *name);
int umate_fs_listdir(const char *path, umate_dir_entry *out, int max_entries);
int umate_fs_readfile(const char *path, char *buf, int max_len);
int umate_fs_writefile(const char *path, const char *buf, int len);
bool umate_fs_unlink(const char *path);
bool umate_fs_mkdir(const char *path);
bool umate_fs_copy(const char *src, const char *dst);

#endif
