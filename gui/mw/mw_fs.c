/* ReUnix project code; not part of original Research Unix V7.
 *
 * Small filesystem access layer for the desktop applications.  It uses the
 * original V7 system calls directly; it never execs a userland utility.
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <v7_sys.h>

#include "mw/mw_fs.h"
#include "mw/mw_shellutil.h"

static char shared_cwd[MW_PATH_MAX] = "/";

const char *mw_fs_cwd(void)
{
    return shared_cwd;
}

void mw_fs_resolve(char *out, int capacity, const char *name)
{
    if (capacity <= 0)
        return;
    mw_path_join(out, (size_t)capacity, shared_cwd, name);
}

int mw_fs_chdir(const char *path)
{
    char resolved[MW_PATH_MAX];

    if (path == NULL)
        return -1;
    mw_fs_resolve(resolved, (int)sizeof(resolved), path);
    if (v7_chdir(resolved) < 0)
        return -1;
    strncpy(shared_cwd, resolved, sizeof(shared_cwd) - 1);
    shared_cwd[sizeof(shared_cwd) - 1] = '\0';
    return 0;
}

static int stat_path(const char *path, struct v7_stat *info)
{
    return v7_stat(path, info);
}

int mw_fs_exists(const char *path)
{
    struct v7_stat info;

    return stat_path(path, &info) == 0;
}

int mw_fs_isdir(const char *path)
{
    struct v7_stat info;

    if (stat_path(path, &info) < 0)
        return 0;
    return (info.st_mode & V7_S_IFMT) == V7_S_IFDIR;
}

static void copy_entry_name(char *destination, const char *source)
{
    int index;

    for (index = 0; index < MW_FS_MAX_NAME - 1 && source[index] != '\0'; index++)
        destination[index] = source[index];
    destination[index] = '\0';
}

static int compare_entries(const mw_dir_entry *left, const mw_dir_entry *right)
{
    int left_rank = left->is_dir ? 0 : 1;
    int right_rank = right->is_dir ? 0 : 1;

    if (left_rank != right_rank)
        return left_rank - right_rank;
    return strcmp(left->name, right->name);
}

static void sort_entries(mw_dir_entry *entries, int count)
{
    int index;

    for (index = 1; index < count; index++) {
        mw_dir_entry current = entries[index];
        int position = index;

        while (position > 0 && compare_entries(&entries[position - 1], &current) > 0) {
            entries[position] = entries[position - 1];
            position--;
        }
        entries[position] = current;
    }
}

int mw_fs_listdir(const char *path, mw_dir_entry *entries, int max_entries)
{
    struct v7_direct record;
    struct v7_stat info;
    char resolved[MW_PATH_MAX];
    int directory;
    int count = 0;

    if (entries == NULL || max_entries <= 0)
        return -1;
    mw_fs_resolve(resolved, (int)sizeof(resolved), path);
    if (stat_path(resolved, &info) < 0)
        return -1;
    if ((info.st_mode & V7_S_IFMT) != V7_S_IFDIR)
        return -1;

    directory = v7_open(resolved, V7_O_RDONLY);
    if (directory < 0)
        return -1;
    while (count < max_entries &&
           v7_read(directory, &record, sizeof(record)) == (int)sizeof(record)) {
        mw_dir_entry entry;
        char child[MW_PATH_MAX];
        struct v7_stat child_info;

        if (record.d_ino == 0 || record.d_name[0] == '\0')
            continue;
        if (strcmp(record.d_name, ".") == 0 || strcmp(record.d_name, "..") == 0)
            continue;
        memset(&entry, 0, sizeof(entry));
        copy_entry_name(entry.name, record.d_name);

        mw_path_join(child, sizeof(child), resolved, record.d_name);
        if (stat_path(child, &child_info) == 0) {
            entry.mode = child_info.st_mode;
            entry.size = child_info.st_size;
            entry.is_dir = (child_info.st_mode & V7_S_IFMT) == V7_S_IFDIR;
        }
        entries[count++] = entry;
    }
    (void)v7_close(directory);
    sort_entries(entries, count);
    return count;
}

int mw_fs_readfile(const char *path, char *buffer, int capacity)
{
    char resolved[MW_PATH_MAX];
    int descriptor;
    int total = 0;

    if (buffer == NULL || capacity <= 1)
        return -1;
    mw_fs_resolve(resolved, (int)sizeof(resolved), path);
    descriptor = v7_open(resolved, V7_O_RDONLY);
    if (descriptor < 0)
        return -1;
    while (total < capacity - 1) {
        int count = v7_read(descriptor, buffer + total, (size_t)(capacity - 1 - total));

        if (count <= 0)
            break;
        total += count;
    }
    (void)v7_close(descriptor);
    buffer[total] = '\0';
    return total;
}

int mw_fs_writefile(const char *path, const char *buffer, int length)
{
    char resolved[MW_PATH_MAX];
    int descriptor;
    int written = 0;

    if (buffer == NULL || length < 0)
        return -1;
    mw_fs_resolve(resolved, (int)sizeof(resolved), path);
    descriptor = v7_creat(resolved, 0644);
    if (descriptor < 0)
        return -1;
    while (written < length) {
        int count = v7_write(descriptor, buffer + written, (size_t)(length - written));

        if (count <= 0)
            break;
        written += count;
    }
    (void)v7_close(descriptor);
    return written == length ? written : -1;
}

int mw_fs_mkdir(const char *path)
{
    char resolved[MW_PATH_MAX];
    char dot[MW_PATH_MAX + 4];
    char dotdot[MW_PATH_MAX + 4];
    char parent[MW_PATH_MAX];
    char *slash;

    if (path == NULL || *path == '\0')
        return -1;
    mw_fs_resolve(resolved, (int)sizeof(resolved), path);
    if (v7_mknod(resolved, V7_S_IFDIR | 0755, 0) < 0)
        return -1;
    snprintf(dot, sizeof(dot), "%s/.", resolved);
    if (v7_link(resolved, dot) < 0) {
        (void)v7_unlink(resolved);
        return -1;
    }
    strncpy(parent, resolved, sizeof(parent) - 1);
    parent[sizeof(parent) - 1] = '\0';
    slash = strrchr(parent, '/');
    if (slash != NULL) {
        if (slash == parent)
            slash[1] = '\0';
        else
            *slash = '\0';
    } else {
        strcpy(parent, "/");
    }
    snprintf(dotdot, sizeof(dotdot), "%s/..", resolved);
    if (v7_link(parent, dotdot) < 0) {
        (void)v7_unlink(dot);
        (void)v7_unlink(resolved);
        return -1;
    }
    return 0;
}
