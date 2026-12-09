/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "umate/umate_fs.h"

#include <stdio.h>
#include <string.h>
#include <v7_sys.h>

static char current_cwd[UMATE_PATH_MAX] = "/home/reunix";

const char *umate_fs_cwd(void)
{
    return current_cwd;
}

void umate_fs_join(char *out, int cap, const char *dir, const char *name)
{
    size_t dlen;

    if (out == NULL || cap <= 0)
        return;
    if (dir == NULL || dir[0] == '\0' || strcmp(dir, "/") == 0) {
        (void)snprintf(out, (size_t)cap, "/%s", name != NULL ? name : "");
        return;
    }
    dlen = strlen(dir);
    if (dir[dlen - 1U] == '/')
        (void)snprintf(out, (size_t)cap, "%s%s", dir, name != NULL ? name : "");
    else
        (void)snprintf(out, (size_t)cap, "%s/%s", dir, name != NULL ? name : "");
}

void umate_fs_resolve(char *out, int cap, const char *path)
{
    if (out == NULL || cap <= 0)
        return;
    if (path == NULL || path[0] == '\0') {
        (void)snprintf(out, (size_t)cap, "%s", current_cwd);
        return;
    }
    if (path[0] == '/')
        (void)snprintf(out, (size_t)cap, "%s", path);
    else
        umate_fs_join(out, cap, current_cwd, path);
}

bool umate_fs_chdir(const char *path)
{
    char resolved[UMATE_PATH_MAX];
    struct v7_stat st;

    umate_fs_resolve(resolved, (int)sizeof(resolved), path);
    if (v7_stat(resolved, &st) < 0 || (st.st_mode & V7_S_IFMT) != V7_S_IFDIR)
        return false;
    if (v7_chdir(resolved) < 0)
        return false;
    (void)snprintf(current_cwd, sizeof(current_cwd), "%s", resolved);
    return true;
}

int umate_fs_listdir(const char *path, umate_dir_entry *out, int max_entries)
{
    char resolved[UMATE_PATH_MAX];
    struct v7_direct dent;
    int fd;
    int count = 0;

    if (out == NULL || max_entries <= 0)
        return -1;
    umate_fs_resolve(resolved, (int)sizeof(resolved), path);
    fd = v7_open(resolved, V7_O_RDONLY);
    if (fd < 0)
        return -1;

    while (count < max_entries && v7_read(fd, &dent, sizeof(dent)) == (int)sizeof(dent)) {
        char full[UMATE_PATH_MAX];
        struct v7_stat st;
        size_t i;

        if (dent.d_ino == 0U)
            continue;
        for (i = 0U; i < 14U && dent.d_name[i] != '\0'; i++)
            out[count].name[i] = dent.d_name[i];
        out[count].name[i] = '\0';
        umate_fs_join(full, (int)sizeof(full), resolved, out[count].name);
        if (v7_stat(full, &st) == 0) {
            out[count].size = (uint32_t)(st.st_size > 0 ? st.st_size : 0);
            out[count].mode = st.st_mode;
            out[count].is_dir = ((st.st_mode & V7_S_IFMT) == V7_S_IFDIR);
        } else {
            out[count].size = 0U;
            out[count].mode = 0U;
            out[count].is_dir = false;
        }
        count++;
    }
    (void)v7_close(fd);
    return count;
}

int umate_fs_readfile(const char *path, char *buf, int max_len)
{
    char resolved[UMATE_PATH_MAX];
    int fd;
    int total = 0;

    if (buf == NULL || max_len <= 0)
        return -1;
    umate_fs_resolve(resolved, (int)sizeof(resolved), path);
    fd = v7_open(resolved, V7_O_RDONLY);
    if (fd < 0)
        return -1;

    while (total < max_len) {
        int n = v7_read(fd, buf + total, (size_t)(max_len - total));
        if (n <= 0)
            break;
        total += n;
    }
    (void)v7_close(fd);
    return total;
}

int umate_fs_writefile(const char *path, const char *buf, int len)
{
    char resolved[UMATE_PATH_MAX];
    int fd;
    int written = 0;

    if (buf == NULL || len < 0)
        return -1;
    umate_fs_resolve(resolved, (int)sizeof(resolved), path);
    fd = v7_creat(resolved, 0644);
    if (fd < 0)
        return -1;

    while (written < len) {
        int n = v7_write(fd, buf + written, (size_t)(len - written));
        if (n <= 0)
            break;
        written += n;
    }
    (void)v7_close(fd);
    return written == len ? written : -1;
}

bool umate_fs_unlink(const char *path)
{
    char resolved[UMATE_PATH_MAX];

    umate_fs_resolve(resolved, (int)sizeof(resolved), path);
    return v7_unlink(resolved) == 0;
}

bool umate_fs_mkdir(const char *path)
{
    char resolved[UMATE_PATH_MAX];
    char dot[UMATE_PATH_MAX];
    char dotdot[UMATE_PATH_MAX];
    char parent[UMATE_PATH_MAX];
    char *slash;

    umate_fs_resolve(resolved, (int)sizeof(resolved), path);
    if (v7_mknod(resolved, (int)(V7_S_IFDIR | 0755U), 0) < 0)
        return false;
    umate_fs_join(dot, (int)sizeof(dot), resolved, ".");
    umate_fs_join(dotdot, (int)sizeof(dotdot), resolved, "..");
    (void)snprintf(parent, sizeof(parent), "%s", resolved);
    slash = strrchr(parent, '/');
    if (slash == NULL || slash == parent)
        (void)snprintf(parent, sizeof(parent), "/");
    else
        *slash = '\0';
    (void)v7_link(resolved, dot);
    (void)v7_link(parent, dotdot);
    return true;
}

bool umate_fs_copy(const char *src, const char *dst)
{
    char buf[512];
    char rsrc[UMATE_PATH_MAX];
    char rdst[UMATE_PATH_MAX];
    int sfd;
    int dfd;
    int n;

    umate_fs_resolve(rsrc, (int)sizeof(rsrc), src);
    umate_fs_resolve(rdst, (int)sizeof(rdst), dst);
    sfd = v7_open(rsrc, V7_O_RDONLY);
    if (sfd < 0)
        return false;
    dfd = v7_creat(rdst, 0644);
    if (dfd < 0) {
        (void)v7_close(sfd);
        return false;
    }
    while ((n = v7_read(sfd, buf, sizeof(buf))) > 0) {
        if (v7_write(dfd, buf, (size_t)n) != n) {
            (void)v7_close(sfd);
            (void)v7_close(dfd);
            return false;
        }
    }
    (void)v7_close(sfd);
    (void)v7_close(dfd);
    return true;
}
