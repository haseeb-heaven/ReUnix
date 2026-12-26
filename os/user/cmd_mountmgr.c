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
#define LINE_MAX_LEN 1024

struct mount_counts {
    int mounted;
    int skipped;
    int failed;
};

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

static int has_two_fields(const char *buf)
{
    int fields = 0;
    int in_field = 0;

    for (const char *p = buf; *p; p++) {
        if (*p == ' ' || *p == '\t' || *p == '\n') {
            in_field = 0;
        } else if (!in_field) {
            in_field = 1;
            fields++;
        }
    }
    return fields >= 2;
}

static int read_mtab(char *buf, int cap)
{
    int n = read_file(MTAB, buf, cap);

    if (n < 0) {
        buf[0] = '\0';
        return 0;
    }
    for (int i = 0; i < n; i++) {
        if (buf[i] == '\0' || buf[i] == '\r') {
            buf[i] = '\0';
            break;
        }
    }
    if (buf[0] != '/' || !has_two_fields(buf))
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

static int parse_line(const char *line, char *dev, int dcap, char *dir, int dcap2, char *mode, int mcap)
{
    const char *p = line;
    int i = 0;

    while (*p == ' ' || *p == '\t')
        p++;
    if (*p == '#' || *p == '\n' || *p == '\0')
        return 0;
    while (p[i] && p[i] != ' ' && p[i] != '\t' && p[i] != '\n' && i + 1 < dcap) {
        dev[i] = p[i];
        i++;
    }
    dev[i] = '\0';
    p += i;
    while (*p == ' ' || *p == '\t')
        p++;
    i = 0;
    while (p[i] && p[i] != ' ' && p[i] != '\t' && p[i] != '\n' && i + 1 < dcap2) {
        dir[i] = p[i];
        i++;
    }
    dir[i] = '\0';
    p += i;
    while (*p == ' ' || *p == '\t')
        p++;
    i = 0;
    while (p[i] && p[i] != ' ' && p[i] != '\t' && p[i] != '\n' && i + 1 < mcap) {
        mode[i] = p[i];
        i++;
    }
    mode[i] = '\0';
    return dev[0] != '\0' && dir[0] != '\0';
}

static int mtab_has(const char *mtab, const char *dir, const char *dev)
{
    const char *p = mtab;

    while (*p) {
        const char *eol = p;
        char e_dev[32];
        char e_dir[32];
        char e_mode[16];

        while (*eol && *eol != '\n')
            eol++;
        {
            int len = (int)(eol - p);
            char line[128];
            if (len >= (int)sizeof(line))
                len = (int)sizeof(line) - 1;
            memcpy(line, p, (size_t)len);
            line[len] = '\0';
            if (parse_line(line, e_dev, (int)sizeof(e_dev), e_dir, (int)sizeof(e_dir),
                           e_mode, (int)sizeof(e_mode))) {
                if (strcmp(e_dev, dev) == 0 || strcmp(e_dir, dir) == 0)
                    return 1;
            }
        }
        p = *eol ? eol + 1 : eol;
    }
    return 0;
}

static int append_line(char *buf, int cap, const char *line)
{
    int used = (int)strlen(buf);
    int l = (int)strlen(line);

    if (used + l + 1 >= cap)
        return -1;
    memcpy(buf + used, line, (size_t)l);
    buf[used + l] = '\0';
    return 0;
}

static int add_mtab(const char *dev, const char *dir, int ro)
{
    char mtab[LINE_MAX_LEN];
    char line[160];
    const char *mode = ro ? "ro" : "rw";

    read_mtab(mtab, (int)sizeof(mtab));
    snprintf(line, sizeof(line), "%s %s %s 0 0\n", dev, dir, mode);
    if (append_line(mtab, (int)sizeof(mtab), line) < 0)
        return -1;
    return write_file(MTAB, mtab);
}

static void mount_result(const char *dev, const char *dir, int ro, struct mount_counts *ct)
{
    char mtab[LINE_MAX_LEN];

    read_mtab(mtab, (int)sizeof(mtab));
    if (mtab[0] != '\0' && mtab_has(mtab, dir, dev)) {
        printf("MOUNTMGR_ALREADY dev=%s dir=%s\n", dev, dir);
        ct->skipped++;
        return;
    }
    if (v7_mount(dev, dir, ro) < 0) {
        if (v7_errno == 16) { /* EBUSY: already mounted, not in /etc/mtab */
            add_mtab(dev, dir, ro);
            printf("MOUNTMGR_ALREADY dev=%s dir=%s reason=busy\n", dev, dir);
            ct->skipped++;
        } else {
            printf("MOUNTMGR_FAILED dev=%s dir=%s errno=%d\n", dev, dir, v7_errno);
            ct->failed++;
        }
        return;
    }
    add_mtab(dev, dir, ro);
    printf("MOUNTMGR_MOUNTED dev=%s dir=%s\n", dev, dir);
    ct->mounted++;
}

static int mount_all(void)
{
    char fstab[LINE_MAX_LEN];
    struct mount_counts ct = { 0, 0, 0 };
    const char *p;

    if (read_file(FSTAB, fstab, (int)sizeof(fstab)) < 0) {
        printf("MOUNTMGR_FAIL no /etc/fstab (errno %d)\n", v7_errno);
        return 1;
    }
    p = fstab;
    while (*p) {
        const char *eol = p;
        char dev[32];
        char dir[32];
        char mode[16];

        while (*eol && *eol != '\n')
            eol++;
        {
            int len = (int)(eol - p);
            char line[128];
            if (len >= (int)sizeof(line))
                len = (int)sizeof(line) - 1;
            memcpy(line, p, (size_t)len);
            line[len] = '\0';
            if (parse_line(line, dev, (int)sizeof(dev), dir, (int)sizeof(dir),
                           mode, (int)sizeof(mode)))
                mount_result(dev, dir, strcmp(mode, "ro") == 0, &ct);
        }
        p = *eol ? eol + 1 : eol;
    }
    printf("MOUNTMGR_DONE mounted=%d skipped=%d failed=%d\n", ct.mounted, ct.skipped, ct.failed);
    return ct.failed ? 1 : 0;
}

static int show_status(void)
{
    char mtab[LINE_MAX_LEN];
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
        char line[128];
        char dev[32];
        char dir[32];
        char mode[16];
        int len;

        while (*eol && *eol != '\n')
            eol++;
        len = (int)(eol - p);
        if (len >= (int)sizeof(line))
            len = (int)sizeof(line) - 1;
        memcpy(line, p, (size_t)len);
        line[len] = '\0';
        if (parse_line(line, dev, (int)sizeof(dev), dir, (int)sizeof(dir),
                       mode, (int)sizeof(mode))) {
            printf("MOUNT %s %s\n", dev, dir);
            count++;
        }
        p = *eol ? eol + 1 : eol;
    }
    printf("MOUNTMGR_STATUS mounts=%d\n", count);
    return 0;
}

static int mtab_find(const char *mtab, const char *target, char *dev, char *dir)
{
    const char *p = mtab;

    while (*p) {
        const char *eol = p;
        char line[128];
        char mode[16];
        int len;

        while (*eol && *eol != '\n')
            eol++;
        len = (int)(eol - p);
        if (len >= (int)sizeof(line))
            len = (int)sizeof(line) - 1;
        memcpy(line, p, (size_t)len);
        line[len] = '\0';
        if (parse_line(line, dev, 32, dir, 32, mode, (int)sizeof(mode))) {
            if (strcmp(target, dir) == 0 || strcmp(target, dev) == 0)
                return 1;
        }
        p = *eol ? eol + 1 : eol;
    }
    return 0;
}

static void rebuild_mtab_without(const char *mtab, const char *skip_dev,
                                 const char *skip_dir, char *out, int cap)
{
    const char *p = mtab;

    out[0] = '\0';
    while (*p) {
        const char *eol = p;
        char line[128];
        int len;

        while (*eol && *eol != '\n')
            eol++;
        len = (int)(eol - p);
        if (len >= (int)sizeof(line))
            len = (int)sizeof(line) - 1;
        memcpy(line, p, (size_t)len);
        line[len] = '\0';
        if (strncmp(line, skip_dev, strlen(skip_dev)) != 0 &&
            strstr(line, skip_dir) == NULL) {
            if (append_line(out, cap, line) == 0)
                append_line(out, cap, "\n");
        }
        p = *eol ? eol + 1 : eol;
    }
}

static int umount_target(const char *target)
{
    char mtab[LINE_MAX_LEN];
    char out[LINE_MAX_LEN];
    char dev[32];
    char dir[32];

    read_mtab(mtab, (int)sizeof(mtab));
    if (mtab[0] == '\0' || !mtab_find(mtab, target, dev, dir)) {
        printf("MOUNTMGR_NOT_MOUNTED target=%s\n", target);
        return 1;
    }
    if (v7_umount(dev) < 0) {
        printf("MOUNTMGR_UMOUNT_FAILED dev=%s errno=%d\n", dev, v7_errno);
        return 1;
    }
    printf("MOUNTMGR_UMOUNTED dev=%s dir=%s\n", dev, dir);
    rebuild_mtab_without(mtab, dev, dir, out, (int)sizeof(out));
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
