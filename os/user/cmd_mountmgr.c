/* ReUnix project code; not part of original Research Unix V7. */
/*
 * /usr/bin/mountmgr - mount manager driven by /etc/fstab (device, mountpoint,
 * rw/ro). Maintains /etc/mtab and reports per-entry outcomes.
 *   mountmgr -a          mount every fstab entry not already mounted
 *   mountmgr status      list mounted filesystems from /etc/mtab
 *   mountmgr umount <dir|device>
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "v7_sys.h"

#define FSTAB "/etc/fstab"
#define MTAB "/etc/mtab"

static int read_file(const char *path, char *buf, int max)
{
    int fd = v7_open(path, V7_O_RDONLY);
    int n;

    if (fd < 0)
        return -1;
    n = v7_read(fd, buf, max - 1);
    v7_close(fd);
    if (n < 0)
        n = 0;
    buf[n] = '\0';
    return n;
}

static int read_mtab(char *buf, int cap)
{
    int n = read_file(MTAB, buf, cap);
    int i;

    if (n < 0) {
        buf[0] = '\0';
        return 0;
    }
    /* The historical V7 /etc/mtab in the base image is a binary record;
     * only keep text lines that start with '/'. */
    for (i = 0; i < n; i++) {
        if (buf[i] == '\0' || buf[i] == '\r') {
            buf[i] = '\0';
            break;
        }
    }
    if (buf[0] != '/' && buf[0] != '\0')
        buf[0] = '\0';
    if (buf[0] != '\0' && strchr(buf, ' ') == NULL)
        buf[0] = '\0';
    return (int)strlen(buf);
}

static int write_file(const char *path, const char *data)
{
    int fd = v7_creat(path, 0644);

    if (fd < 0)
        return -1;
    v7_write(fd, data, (int)strlen(data));
    v7_close(fd);
    return 0;
}

static int mtab_has(const char *mtab, const char *dir, const char *dev)
{
    const char *p = mtab;

    while (*p) {
        const char *eol = p;
        int i = 0;
        const char *f1 = p;
        const char *f2;
        int l1, l2;

        while (*eol && *eol != '\n')
            eol++;
        while (p + i < eol && p[i] != ' ' && p[i] != '\t')
            i++;
        l1 = i;
        f2 = p + i;
        while (f2 < eol && (*f2 == ' ' || *f2 == '\t'))
            f2++;
        l2 = 0;
        while (f2 + l2 < eol && f2[l2] != ' ' && f2[l2] != '\t')
            l2++;
        if ((l1 == (int)strlen(dev) && strncmp(f1, dev, (size_t)l1) == 0) ||
            (l2 == (int)strlen(dir) && strncmp(f2, dir, (size_t)l2) == 0))
            return 1;
        p = *eol ? eol + 1 : eol;
    }
    return 0;
}

static int add_mtab(const char *dev, const char *dir, int ro)
{
    char mtab[1024];
    char line[160];
    read_mtab(mtab, (int)sizeof(mtab));
    snprintf(line, sizeof(line), "%s %s %s 0 0\n", dev, dir, ro ? "ro" : "rw");
    if ((int)(strlen(mtab) + strlen(line)) >= (int)sizeof(mtab) - 1)
        return -1;
    strcat(mtab, line);
    return write_file(MTAB, mtab);
}

static int mount_all(void)
{
    char fstab[1024];
    char mtab[1024];
    const char *p;
    int mounted = 0, skipped = 0, failed = 0;
    int n = read_file(FSTAB, fstab, (int)sizeof(fstab));

    if (n < 0) {
        printf("MOUNTMGR_FAIL no /etc/fstab (errno %d)\n", v7_errno);
        return 1;
    }
    p = fstab;
    while (*p) {
        const char *eol = p;
        char dev[32], dir[32], mode[16];
        int i = 0, j = 0, k = 0;

        while (*eol && *eol != '\n')
            eol++;
        while (p < eol && *p == ' ')
            p++;
        if (p >= eol || *p == '#') {
            p = *eol ? eol + 1 : eol;
            continue;
        }
        while (p + i < eol && p[i] != ' ' && p[i] != '\t' && i < 30)
            i++;
        memcpy(dev, p, (size_t)i);
        dev[i] = '\0';
        {
            const char *q = p + i;
            while (q < eol && (*q == ' ' || *q == '\t'))
                q++;
            while (q + j < eol && q[j] != ' ' && q[j] != '\t' && j < 30)
                j++;
            memcpy(dir, q, (size_t)j);
            dir[j] = '\0';
            q += j;
            while (q < eol && (*q == ' ' || *q == '\t'))
                q++;
            while (q + k < eol && q[k] != ' ' && q[k] != '\t' && k < 14) {
                mode[k] = q[k];
                k++;
            }
            mode[k] = '\0';
        }
        p = *eol ? eol + 1 : eol;
        if (dev[0] == '\0' || dir[0] == '\0')
            continue;
        read_mtab(mtab, (int)sizeof(mtab));
        if (mtab[0] != '\0' && mtab_has(mtab, dir, dev)) {
            printf("MOUNTMGR_ALREADY dev=%s dir=%s\n", dev, dir);
            skipped++;
            continue;
        }
        if (v7_mount(dev, dir, strcmp(mode, "ro") == 0 ? 1 : 0) < 0) {
            if (v7_errno == 16) { /* EBUSY: already mounted, not in /etc/mtab */
                add_mtab(dev, dir, strcmp(mode, "ro") == 0);
                printf("MOUNTMGR_ALREADY dev=%s dir=%s reason=busy\n", dev, dir);
                skipped++;
            } else {
                printf("MOUNTMGR_FAILED dev=%s dir=%s errno=%d\n", dev, dir, v7_errno);
                failed++;
            }
        } else {
            add_mtab(dev, dir, strcmp(mode, "ro") == 0);
            printf("MOUNTMGR_MOUNTED dev=%s dir=%s\n", dev, dir);
            mounted++;
        }
    }
    printf("MOUNTMGR_DONE mounted=%d skipped=%d failed=%d\n", mounted, skipped, failed);
    return failed ? 1 : 0;
}

static int show_status(void)
{
    char mtab[1024];
    const char *p;
    int count = 0;
    read_mtab(mtab, (int)sizeof(mtab));
    if (mtab[0] == '\0') {
        printf("MOUNTMGR_STATUS mounts=0\n");
        return 0;
    }
    p = mtab;
    while (*p) {
        const char *eol = p;
        char dev[32], dir[32];
        int i = 0, j = 0;

        while (*eol && *eol != '\n')
            eol++;
        while (p + i < eol && p[i] != ' ' && i < 30)
            i++;
        memcpy(dev, p, (size_t)i);
        dev[i] = '\0';
        {
            const char *q = p + i;
            while (q < eol && *q == ' ')
                q++;
            while (q + j < eol && q[j] != ' ' && j < 30)
                j++;
            memcpy(dir, q, (size_t)j);
            dir[j] = '\0';
        }
        if (dev[0] && dir[0]) {
            printf("MOUNT %s %s\n", dev, dir);
            count++;
        }
        p = *eol ? eol + 1 : eol;
    }
    printf("MOUNTMGR_STATUS mounts=%d\n", count);
    return 0;
}

static int umount_target(const char *target)
{
    char mtab[1024];
    char out[1024];
    const char *p;
    int found = 0;
    read_mtab(mtab, (int)sizeof(mtab));
    if (mtab[0] == '\0') {
        printf("MOUNTMGR_NOT_MOUNTED target=%s\n", target);
        return 1;
    }
    out[0] = '\0';
    p = mtab;
    while (*p) {
        const char *eol = p;
        char dev[32], dir[32];
        int i = 0, j = 0;
        int match;

        while (*eol && *eol != '\n')
            eol++;
        while (p + i < eol && p[i] != ' ' && i < 30)
            i++;
        memcpy(dev, p, (size_t)i);
        dev[i] = '\0';
        {
            const char *q = p + i;
            while (q < eol && *q == ' ')
                q++;
            while (q + j < eol && q[j] != ' ' && j < 30)
                j++;
            memcpy(dir, q, (size_t)j);
            dir[j] = '\0';
        }
        match = (strcmp(target, dir) == 0 || strcmp(target, dev) == 0);
        if (match && !found) {
            found = 1;
            if (v7_umount(dev) < 0) {
                printf("MOUNTMGR_UMOUNT_FAILED dev=%s errno=%d\n", dev, v7_errno);
                return 1;
            }
            printf("MOUNTMGR_UMOUNTED dev=%s dir=%s\n", dev, dir);
        } else {
            int len = (int)((eol - p));
            if (len > 0 && (int)(strlen(out) + len + 2) < (int)sizeof(out)) {
                memcpy(out + strlen(out), p, (size_t)len);
                strcat(out, "\n");
            }
        }
        p = *eol ? eol + 1 : eol;
    }
    if (!found) {
        printf("MOUNTMGR_NOT_MOUNTED target=%s\n", target);
        return 1;
    }
    write_file(MTAB, out);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 2 || strcmp(argv[1], "-a") == 0)
        return mount_all();
    if (strcmp(argv[1], "status") == 0)
        return show_status();
    if (strcmp(argv[1], "umount") == 0 && argc >= 3)
        return umount_target(argv[2]);
    printf("usage: mountmgr [-a|status|umount <target>]\n");
    return 1;
}
