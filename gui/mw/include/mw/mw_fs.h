/* ReUnix project code; not part of original Research Unix V7. */

#ifndef MW_FS_H
#define MW_FS_H

#include <stdint.h>

#define MW_FS_MAX_NAME 15
#define MW_FS_MAX_ENTRIES 64
#define MW_FS_MAX_FILE 4096

typedef struct mw_dir_entry {
    char name[MW_FS_MAX_NAME];
    uint16_t mode;
    int32_t size;
    int is_dir;
} mw_dir_entry;

/* Shared desktop working directory, kept in sync with chdir(2). */
const char *mw_fs_cwd(void);

/* Change the shared working directory.  Returns 0 on success. */
int mw_fs_chdir(const char *path);

/* Resolve name against the shared working directory into out. */
void mw_fs_resolve(char *out, int capacity, const char *name);

/* Read a directory, sorted with subdirectories first.  Returns the entry
 * count, or -1 on error.  "." and ".." are not returned. */
int mw_fs_listdir(const char *path, mw_dir_entry *entries, int max_entries);

/* Read a whole file into a NUL-terminated buffer.  Returns the length, or
 * -1 on error. */
int mw_fs_readfile(const char *path, char *buffer, int capacity);

/* Truncate and write a file.  Returns the byte count, or -1 on error. */
int mw_fs_writefile(const char *path, const char *buffer, int length);

/* Non-zero when the path exists. */
int mw_fs_exists(const char *path);

/* Non-zero when the path is a directory. */
int mw_fs_isdir(const char *path);

/* Create a directory with V7 mknod/link semantics.  Returns 0 on success. */
int mw_fs_mkdir(const char *path);

#endif
