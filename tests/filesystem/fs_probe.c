/* ReUnix project code; not part of original Research Unix V7.
 * Guest-side V7 filesystem behaviour probes for tests/filesystem.
 * Run inside ReUnix by tests/filesystem/run-qemu-fs-tests.sh. */

#include <stdio.h>
#include <string.h>

#include <v7_sys.h>

/* V7 errno values (kernel/h/user.h). */
#define V7_EPERM 1
#define V7_ENOENT 2
#define V7_EIO 5
#define V7_EBADF 9
#define V7_EACCES 13
#define V7_EBUSY 16
#define V7_EEXIST 17
#define V7_EXDEV 18
#define V7_ENOTDIR 20
#define V7_EISDIR 21
#define V7_ENOSPC 28

#define FSP_DIR "/tmp/fsp"

static int failures;

static int32_t free_block_count(int *ok);

static void pass(const char *label)
{
    printf("PASS %s\n", label);
}

static void fail(const char *label, int rc, int err)
{
    printf("FAIL %s rc=%d errno=%d\n", label, rc, err);
    failures++;
}

static void expect_ok(const char *label, int rc)
{
    if (rc >= 0) {
        pass(label);
    } else {
        fail(label, rc, v7_errno);
    }
}

static void expect_err(const char *label, int rc, int error)
{
    if (rc == -1 && v7_errno == error) {
        pass(label);
    } else {
        fail(label, rc, v7_errno);
    }
}

static void expect_int(const char *label, int got, int want)
{
    if (got == want) {
        pass(label);
    } else {
        printf("FAIL %s got=%d want=%d\n", label, got, want);
        failures++;
    }
}

/* V7 sync (syscall 36) is not in the V7 libc wrapper table. */
static void fs_sync(void)
{
    __asm__ __volatile__("movl $36, %%eax\n\tint $0x30"
                         :
                         :
                         : "eax", "memory");
}

static int write_full(int fd, const void *buffer, int count)
{
    const char *cursor = (const char *)buffer;
    int written = 0;

    while (written < count) {
        int rc = v7_write(fd, cursor + written, (size_t)(count - written));
        if (rc <= 0) {
            return written > 0 ? written : -1;
        }
        written += rc;
    }
    return written;
}

static int read_full(int fd, void *buffer, int count)
{
    char *cursor = (char *)buffer;
    int total = 0;

    while (total < count) {
        int rc = v7_read(fd, cursor + total, (size_t)(count - total));
        if (rc <= 0) {
            break;
        }
        total += rc;
    }
    return total;
}

static void fill_pattern(uint8_t *block, unsigned index)
{
    unsigned j;

    for (j = 0; j < 512U; j++) {
        block[j] = (uint8_t)((index * 131U + j * 7U + 17U) & 0xffU);
    }
}

static void test_create_write_read(void)
{
    const char *path = FSP_DIR "/rw";
    char buffer[64];
    struct v7_stat st;
    int fd;
    int rc;

    fd = v7_creat(path, 0644);
    if (fd < 0) {
        fail("creat rw", fd, v7_errno);
        return;
    }
    rc = write_full(fd, "alpha\n", 6);
    expect_int("write 6 bytes", rc, 6);
    rc = (int)v7_lseek(fd, 0, 2);
    expect_int("lseek end", rc, 6);
    rc = write_full(fd, "beta\n", 5);
    expect_int("append 5 bytes", rc, 5);
    expect_ok("close rw", v7_close(fd));
    v7_errno = 0;
    expect_ok("stat rw", v7_stat(path, &st));
    expect_int("rw size", (int)st.st_size, 11);
    expect_int("rw type", (int)(st.st_mode & V7_S_IFMT), (int)V7_S_IFREG);

    fd = v7_open(path, V7_O_RDONLY);
    if (fd < 0) {
        fail("open rw", fd, v7_errno);
        return;
    }
    memset(buffer, 0, sizeof(buffer));
    rc = read_full(fd, buffer, 11);
    expect_int("read 11 bytes", rc, 11);
    if (strcmp(buffer, "alpha\nbeta\n") == 0) {
        pass("read content");
    } else {
        printf("FAIL read content got=%s\n", buffer);
        failures++;
    }
    expect_ok("close rw read", v7_close(fd));

    /* Two open descriptors keep independent offsets. */
    {
        int fd1 = v7_open(path, V7_O_RDONLY);
        int fd2 = v7_open(path, V7_O_RDONLY);
        char one = 0;
        char two = 0;

        if (fd1 < 0 || fd2 < 0) {
            fail("two opens", -1, v7_errno);
        } else {
            (void)v7_lseek(fd1, 6, 0);
            (void)v7_read(fd1, &one, 1);
            (void)v7_read(fd2, &two, 1);
            if (one == 'b' && two == 'a') {
                pass("independent file offsets");
            } else {
                printf("FAIL independent offsets one=%c two=%c\n", one, two);
                failures++;
            }
            (void)v7_close(fd1);
            (void)v7_close(fd2);
        }
    }

    /* creat() on an existing file truncates it (V7 open1 trf=1). */
    fd = v7_creat(path, 0644);
    if (fd < 0) {
        fail("creat truncate", fd, v7_errno);
    } else {
        expect_ok("write after truncate", write_full(fd, "z", 1));
        expect_ok("close truncated", v7_close(fd));
        expect_ok("stat truncated", v7_stat(path, &st));
        expect_int("truncated size", (int)st.st_size, 1);
        (void)v7_unlink(path);
    }

    /* Unlink while open: the open file stays readable until closed. */
    fd = v7_creat(FSP_DIR "/openub", 0644);
    if (fd < 0) {
        fail("creat open-unlink", fd, v7_errno);
        return;
    }
    (void)write_full(fd, "still-here", 10);
    (void)v7_close(fd);
    fd = v7_open(FSP_DIR "/openub", V7_O_RDWR);
    if (fd < 0) {
        fail("open open-unlink", fd, v7_errno);
        return;
    }
    expect_ok("unlink while open", v7_unlink(FSP_DIR "/openub"));
    expect_err("new open after unlink", v7_open(FSP_DIR "/openub", V7_O_RDONLY), V7_ENOENT);
    {
        char data[16];
        memset(data, 0, sizeof(data));
        rc = (int)v7_lseek(fd, 0, 0);
        expect_int("lseek open fd", rc, 0);
        rc = read_full(fd, data, 10);
        expect_int("read open fd after unlink", rc, 10);
        if (strcmp(data, "still-here") == 0) {
            pass("open fd survives unlink");
        } else {
            printf("FAIL open fd content got=%s\n", data);
            failures++;
        }
    }
    expect_ok("close unlinked fd", v7_close(fd));
}

static void test_link_semantics(void)
{
    const char *path = FSP_DIR "/hl";
    const char *alias = FSP_DIR "/hl_alias";
    struct v7_stat st1;
    struct v7_stat st2;
    char buffer[16];
    int fd;
    int rc;

    fd = v7_creat(path, 0644);
    if (fd < 0) {
        fail("creat hl", fd, v7_errno);
        return;
    }
    (void)write_full(fd, "hello\n", 6);
    (void)v7_close(fd);
    expect_ok("link hard", v7_link(path, alias));
    expect_err("link existing target", v7_link(path, alias), V7_EEXIST);
    expect_ok("stat hl", v7_stat(path, &st1));
    expect_ok("stat hl alias", v7_stat(alias, &st2));
    expect_int("link nlink", (int)st2.st_nlink, 2);
    if (st1.st_ino == st2.st_ino && st1.st_dev == st2.st_dev) {
        pass("link same inode");
    } else {
        printf("FAIL link same inode %u/%d vs %u/%d\n", st1.st_ino, st1.st_dev,
               st2.st_ino, st2.st_dev);
        failures++;
    }

    /* Write through the alias is visible through the original name. */
    fd = v7_open(alias, V7_O_WRONLY);
    if (fd >= 0) {
        (void)v7_lseek(fd, 0, 0);
        (void)write_full(fd, "HELLO\n", 6);
        (void)v7_close(fd);
    }
    fd = v7_open(path, V7_O_RDONLY);
    memset(buffer, 0, sizeof(buffer));
    rc = fd >= 0 ? read_full(fd, buffer, 6) : -1;
    if (rc == 6 && strcmp(buffer, "HELLO\n") == 0) {
        pass("write through hard link");
    } else {
        fail("write through hard link", rc, v7_errno);
    }
    if (fd >= 0) {
        (void)v7_close(fd);
    }

    expect_ok("unlink original", v7_unlink(path));
    expect_ok("stat alias after unlink", v7_stat(alias, &st2));
    expect_int("alias nlink after unlink", (int)st2.st_nlink, 1);
    expect_err("open unlinked original", v7_open(path, V7_O_RDONLY), V7_ENOENT);
    fd = v7_open(alias, V7_O_RDONLY);
    memset(buffer, 0, sizeof(buffer));
    rc = fd >= 0 ? read_full(fd, buffer, 6) : -1;
    if (rc == 6 && strcmp(buffer, "HELLO\n") == 0) {
        pass("data survives one unlink");
    } else {
        fail("data survives one unlink", rc, v7_errno);
    }
    if (fd >= 0) {
        (void)v7_close(fd);
    }
    expect_ok("unlink alias", v7_unlink(alias));
    expect_err("stat after last unlink", v7_stat(path, &st2), V7_ENOENT);
}

static void test_cross_device_link(void)
{
    const char *path = FSP_DIR "/xdev";
    int fd = v7_creat(path, 0644);

    if (fd >= 0) {
        (void)write_full(fd, "x", 1);
        (void)v7_close(fd);
    }
    expect_err("link across devices", v7_link(path, "/usr/tmp/fsp_xdev"), V7_EXDEV);
    (void)v7_unlink(path);
}

static void test_permissions(void)
{
    int fd;
    int child;
    int status = 0;

    fd = v7_creat(FSP_DIR "/perm", 0600);
    if (fd < 0) {
        fail("creat perm", fd, v7_errno);
        return;
    }
    (void)write_full(fd, "secret\n", 7);
    (void)v7_close(fd);

    child = v7_fork();
    if (child == 0) {
        int cfail = 0;
        int rc;
        int cfd;

        (void)v7_setuid(12345);
        rc = v7_open(FSP_DIR "/perm", V7_O_RDONLY);
        if (rc < 0 && v7_errno == V7_EACCES) {
            printf("PASS unprivileged read denied\n");
        } else {
            printf("FAIL unprivileged read denied rc=%d errno=%d\n", rc, v7_errno);
            cfail++;
        }
        if (rc >= 0) {
            (void)v7_close(rc);
        }
        rc = v7_open(FSP_DIR "/perm", V7_O_WRONLY);
        if (rc < 0 && v7_errno == V7_EACCES) {
            printf("PASS unprivileged write denied\n");
        } else {
            printf("FAIL unprivileged write denied rc=%d errno=%d\n", rc, v7_errno);
            cfail++;
        }
        if (rc >= 0) {
            (void)v7_close(rc);
        }
        rc = v7_chmod(FSP_DIR "/perm", 0644);
        if (rc < 0 && v7_errno == V7_EPERM) {
            printf("PASS non-owner chmod denied\n");
        } else {
            printf("FAIL non-owner chmod denied rc=%d errno=%d\n", rc, v7_errno);
            cfail++;
        }
        cfd = v7_creat(FSP_DIR "/owned", 0644);
        if (cfd >= 0) {
            (void)write_full(cfd, "mine", 4);
            (void)v7_close(cfd);
            rc = v7_chmod(FSP_DIR "/owned", 0600);
            if (rc == 0) {
                printf("PASS owner chmod\n");
            } else {
                printf("FAIL owner chmod rc=%d errno=%d\n", rc, v7_errno);
                cfail++;
            }
        } else {
            printf("FAIL creat owned rc=%d errno=%d\n", cfd, v7_errno);
            cfail++;
        }
        v7_exit(cfail);
    }
    (void)v7_wait(&status);
    if (((status >> 8) & 0xff) == 0) {
        pass("permission child checks");
    } else {
        printf("FAIL permission child checks status=%d\n", status);
        failures++;
    }

    /* Root grants read permission; an unprivileged reader then succeeds. */
    expect_ok("root chmod 0644", v7_chmod(FSP_DIR "/perm", 0644));
    child = v7_fork();
    if (child == 0) {
        int cfd;
        char data[8];

        (void)v7_setuid(12345);
        cfd = v7_open(FSP_DIR "/perm", V7_O_RDONLY);
        if (cfd < 0) {
            printf("FAIL unprivileged read after chmod rc=%d errno=%d\n", cfd, v7_errno);
            v7_exit(1);
        }
        memset(data, 0, sizeof(data));
        if (read_full(cfd, data, 7) == 7 && strcmp(data, "secret\n") == 0) {
            printf("PASS unprivileged read after chmod\n");
            v7_exit(0);
        }
        printf("FAIL unprivileged read content data=%s\n", data);
        v7_exit(1);
    }
    (void)v7_wait(&status);
    if (((status >> 8) & 0xff) == 0) {
        pass("permission grant child check");
    } else {
        printf("FAIL permission grant child check status=%d\n", status);
        failures++;
    }

    {
        struct v7_stat st;
        expect_ok("stat chmod", v7_stat(FSP_DIR "/perm", &st));
        expect_int("mode after chmod", (int)(st.st_mode & 0777), 0644);
    }
    (void)v7_unlink(FSP_DIR "/perm");
    (void)v7_unlink(FSP_DIR "/owned");
}

static void test_large_file(void)
{
    const char *path = FSP_DIR "/large";
    uint8_t block[512];
    uint8_t readback[512];
    struct v7_stat st;
    int fd;
    int rc;
    unsigned total_blocks = 320U; /* 160 KiB: uses direct, single and double indirect */
    unsigned i;
    int bad = 0;

    fd = v7_creat(path, 0644);
    if (fd < 0) {
        fail("creat large", fd, v7_errno);
        return;
    }
    for (i = 0; i < total_blocks; i++) {
        fill_pattern(block, i);
        rc = write_full(fd, block, 512);
        if (rc != 512) {
            printf("FAIL large write block=%u rc=%d errno=%d\n", i, rc, v7_errno);
            failures++;
            (void)v7_close(fd);
            (void)v7_unlink(path);
            return;
        }
    }
    expect_ok("close large", v7_close(fd));
    expect_ok("stat large", v7_stat(path, &st));
    expect_int("large size", (int)st.st_size, (int)(total_blocks * 512U));

    fd = v7_open(path, V7_O_RDONLY);
    if (fd < 0) {
        fail("open large", fd, v7_errno);
        return;
    }
    for (i = 0; i < total_blocks; i++) {
        fill_pattern(block, i);
        memset(readback, 0, sizeof(readback));
        rc = read_full(fd, readback, 512);
        if (rc != 512 || memcmp(block, readback, 512) != 0) {
            printf("FAIL large verify block=%u rc=%d\n", i, rc);
            bad++;
            break;
        }
    }
    if (bad == 0) {
        pass("large data roundtrip (double indirect)");
    } else {
        failures++;
    }
    expect_ok("close large read", v7_close(fd));

    /* Extend past the current end: creates a hole that reads back as zeros. */
    fd = v7_open(path, V7_O_WRONLY);
    if (fd >= 0) {
        expect_ok("lseek past end", v7_lseek(fd, 170000, 0) == 170000 ? 0 : -1);
        expect_ok("write tail", write_full(fd, "TAIL", 4));
        (void)v7_close(fd);
        expect_ok("stat large extended", v7_stat(path, &st));
        expect_int("extended size", (int)st.st_size, 170004);
        fd = v7_open(path, V7_O_RDONLY);
        if (fd >= 0) {
            memset(readback, 0, 16);
            (void)v7_lseek(fd, 169000, 0);
            rc = read_full(fd, readback, 8);
            if (rc == 8) {
                int zeros = 1;
                unsigned j;
                for (j = 0; j < 8; j++) {
                    if (readback[j] != 0) {
                        zeros = 0;
                    }
                }
                if (zeros) {
                    pass("hole reads zeros");
                } else {
                    printf("FAIL hole reads zeros\n");
                    failures++;
                }
            } else {
                fail("hole read", rc, v7_errno);
            }
            memset(readback, 0, 8);
            (void)v7_lseek(fd, 170000, 0);
            rc = read_full(fd, readback, 4);
            if (rc == 4 && memcmp(readback, "TAIL", 4) == 0) {
                pass("tail after hole");
            } else {
                fail("tail after hole", rc, v7_errno);
            }
            (void)v7_close(fd);
        }
    }
    (void)v7_unlink(path);
}

static void test_sparse_file(void)
{
    const char *path = FSP_DIR "/sparse";
    uint8_t buffer[16];
    struct v7_stat st;
    int fd;
    int rc;

    fd = v7_creat(path, 0644);
    if (fd < 0) {
        fail("creat sparse", fd, v7_errno);
        return;
    }
    rc = (int)v7_lseek(fd, 100000, 0);
    expect_int("lseek sparse", rc, 100000);
    expect_ok("write sparse end", write_full(fd, "END", 3));
    (void)v7_close(fd);
    expect_ok("stat sparse", v7_stat(path, &st));
    expect_int("sparse size", (int)st.st_size, 100003);
    fd = v7_open(path, V7_O_RDONLY);
    if (fd >= 0) {
        memset(buffer, 0xaa, sizeof(buffer));
        rc = read_full(fd, buffer, 8);
        if (rc == 8 && buffer[0] == 0 && buffer[7] == 0) {
            pass("sparse hole zeros");
        } else {
            printf("FAIL sparse hole rc=%d b0=%d b7=%d\n", rc, buffer[0], buffer[7]);
            failures++;
        }
        memset(buffer, 0, sizeof(buffer));
        (void)v7_lseek(fd, 100000, 0);
        rc = read_full(fd, buffer, 3);
        if (rc == 3 && memcmp(buffer, "END", 3) == 0) {
            pass("sparse tail");
        } else {
            fail("sparse tail", rc, v7_errno);
        }
        (void)v7_close(fd);
    }
    (void)v7_unlink(path);
}

static void test_error_paths(void)
{
    int fd;
    char byte = 'x';

    expect_err("open missing", v7_open(FSP_DIR "/nope", V7_O_RDONLY), V7_ENOENT);
    fd = v7_open(FSP_DIR, V7_O_WRONLY);
    expect_err("open dir for write", fd, V7_EISDIR);
    if (fd >= 0) {
        (void)v7_close(fd);
    }
    expect_err("unlink missing", v7_unlink(FSP_DIR "/nope"), V7_ENOENT);
    fd = v7_creat(FSP_DIR "/fd", 0644);
    if (fd >= 0) {
        (void)v7_close(fd);
        expect_err("write closed fd", v7_write(fd, &byte, 1), V7_EBADF);
        expect_err("read closed fd", v7_read(fd, &byte, 1), V7_EBADF);
        expect_err("stat inside file", v7_stat(FSP_DIR "/fd/x", &(struct v7_stat){0}), V7_ENOTDIR);
        (void)v7_unlink(FSP_DIR "/fd");
    }
}


static void test_dir_removal(void)
{
    const char *dir = FSP_DIR "/drec";
    const char *perm_dir = "/tmp/dperm";
    struct v7_stat before;
    struct v7_stat during;
    struct v7_stat after;
    int ok;
    int32_t free_before;
    int32_t free_after;
    int child;
    int status = 0;
    int fd;

    expect_ok("stat parent before dir", v7_stat(FSP_DIR, &before));
    free_before = free_block_count(&ok);
    if (!ok) {
        printf("FAIL dir removal baseline free count\n");
        failures++;
    }

    expect_ok("mknod empty directory", v7_mknod(dir, 040755, 0));
    expect_ok("link directory dot", v7_link(dir, FSP_DIR "/drec/."));
    expect_ok("link directory dotdot", v7_link(FSP_DIR, FSP_DIR "/drec/.."));
    expect_ok("stat parent during dir", v7_stat(FSP_DIR, &during));
    expect_int("parent nlink grows for subdirectory",
               (int)during.st_nlink, (int)before.st_nlink + 1);
    {
        struct v7_stat dotdot;
        expect_ok("stat dir dotdot", v7_stat(FSP_DIR "/drec/..", &dotdot));
        expect_int("dotdot points at parent", (int)dotdot.st_ino, (int)before.st_ino);
    }

    fd = v7_creat(FSP_DIR "/drec/inside", 0644);
    if (fd >= 0) {
        (void)write_full(fd, "x", 1);
        (void)v7_close(fd);
    }
    expect_err("unlink non-empty directory", v7_unlink(dir), V7_EEXIST);
    expect_ok("remove file inside directory", v7_unlink(FSP_DIR "/drec/inside"));
    expect_ok("unlink empty directory", v7_unlink(dir));
    expect_err("stat removed directory", v7_stat(dir, &after), V7_ENOENT);
    expect_ok("stat parent after dir", v7_stat(FSP_DIR, &after));
    expect_int("parent nlink restored after rmdir",
               (int)after.st_nlink, (int)before.st_nlink);
    free_after = free_block_count(&ok);
    if (ok && free_after == free_before) {
        pass("rmdir reclaimed directory block");
    } else {
        printf("FAIL rmdir reclaimed directory block before=%d after=%d ok=%d\n",
               (int)free_before, (int)free_after, ok);
        failures++;
    }

    /* Non-root directory unlink and directory link must fail with EPERM
     * instead of silently returning success. */
    expect_ok("mknod root-writable directory", v7_mknod(perm_dir, 040777, 0));
    expect_ok("link perm dir dot", v7_link(perm_dir, "/tmp/dperm/."));
    expect_ok("link perm dir dotdot", v7_link("/tmp", "/tmp/dperm/.."));
    child = v7_fork();
    if (child == 0) {
        int cfail = 0;
        int rc;
        (void)v7_setuid(12345);
        rc = v7_unlink(perm_dir);
        if (rc < 0 && v7_errno == V7_EPERM) {
            printf("PASS non-root directory unlink denied\n");
        } else {
            printf("FAIL non-root directory unlink rc=%d errno=%d\n", rc, v7_errno);
            cfail++;
        }
        rc = v7_link(perm_dir, "/tmp/dperm2");
        if (rc < 0 && v7_errno == V7_EPERM) {
            printf("PASS non-root directory link denied\n");
        } else {
            printf("FAIL non-root directory link rc=%d errno=%d\n", rc, v7_errno);
            cfail++;
        }
        v7_exit(cfail);
    }
    (void)v7_wait(&status);
    if (((status >> 8) & 0xff) == 0) {
        pass("directory privilege checks");
    } else {
        printf("FAIL directory privilege checks status=%d\n", status);
        failures++;
    }
    expect_ok("root removes permission test directory", v7_unlink(perm_dir));
    (void)free_block_count(&ok);
}

static int run_basic(void)
{
    test_create_write_read();
    test_link_semantics();
    test_cross_device_link();
    test_permissions();
    test_large_file();
    test_sparse_file();
    test_dir_removal();
    test_error_paths();

    if (failures == 0) {
        printf("FSPROBE_BASIC_OK\n");
        return 0;
    }
    printf("FSPROBE_BASIC_FAILED %d\n", failures);
    return 1;
}

static void test_disk_full(void)
{
    const char *path = FSP_DIR "/fill";
    uint8_t block[512];
    int fd;
    int rc;
    long total = 0;
    int err = 0;
    int stop = 0;
    struct v7_stat st;

    fd = v7_creat(path, 0644);
    if (fd < 0) {
        fail("creat fill", fd, v7_errno);
        return;
    }
    memset(block, 0x5a, sizeof(block));
    while (!stop && total < 8L * 1024L * 1024L) {
        rc = v7_write(fd, block, 512);
        if (rc == 512) {
            total += 512;
        } else if (rc < 0) {
            err = v7_errno;
            stop = 1;
        } else {
            /* Short write: continue until the next call reports the error. */
            total += rc;
            if (rc == 0) {
                err = v7_errno;
                stop = 1;
            }
        }
    }
    printf("FSPROBE_FILL_WRITTEN=%ld FSPROBE_FILL_ERRNO=%d\n", total, err);
    if (err == V7_ENOSPC && total > 0) {
        pass("disk full reports ENOSPC");
    } else {
        printf("FAIL disk full errno=%d total=%ld\n", err, total);
        failures++;
    }
    (void)v7_close(fd);
    expect_ok("stat fill", v7_stat(path, &st));
    printf("FSPROBE_FILL_SIZE=%d\n", (int)st.st_size);

    /* The file must still be readable up to its recorded size. */
    fd = v7_open(path, V7_O_RDONLY);
    if (fd >= 0) {
        int first = v7_read(fd, block, 512);
        if (first == 512 && block[0] == 0x5a) {
            pass("partial file readable");
        } else {
            printf("FAIL partial file readable rc=%d b0=%d\n", first, block[0]);
            failures++;
        }
        (void)v7_close(fd);
    }

    expect_ok("unlink fill", v7_unlink(path));

    /* Space must be reusable after the ENOSPC file is removed. */
    fd = v7_creat(FSP_DIR "/after", 0644);
    if (fd >= 0) {
        rc = write_full(fd, "recovered\n", 10);
        (void)v7_close(fd);
        memset(block, 0, 16);
        fd = v7_open(FSP_DIR "/after", V7_O_RDONLY);
        if (fd >= 0) {
            rc = read_full(fd, block, 10);
            (void)v7_close(fd);
        }
        if (rc == 10 && memcmp(block, "recovered\n", 10) == 0) {
            pass("space reusable after disk full");
        } else {
            printf("FAIL space reusable after disk full rc=%d\n", rc);
            failures++;
        }
        (void)v7_unlink(FSP_DIR "/after");
    } else {
        fail("creat after disk full", fd, v7_errno);
    }
}

static int run_fill(void)
{
    test_disk_full();
    if (failures == 0) {
        printf("FSPROBE_FILL_OK\n");
        return 0;
    }
    printf("FSPROBE_FILL_FAILED %d\n", failures);
    return 1;
}

/* Walk the V7 superblock free list the same way V7 df(1) does. */
static int32_t free_block_count(int *ok)
{
    uint8_t sector[512];
    uint8_t chain[512];
    int32_t free_list[50];
    int32_t fsize = 0;
    int32_t isize = 0;
    int32_t nfree = 0;
    int32_t count = 0;
    int fd;
    unsigned hops = 0;

    *ok = 0;
    fs_sync();
    fd = v7_open("/dev/hd0a", V7_O_RDONLY);
    if (fd < 0) {
        printf("ACCT_WALK_FAIL open errno=%d\n", v7_errno);
        return -1;
    }
    if (v7_lseek(fd, 512, 0) != 512 || read_full(fd, sector, 512) != 512) {
        printf("ACCT_WALK_FAIL superblock read\n");
        (void)v7_close(fd);
        return -1;
    }
    memcpy(&isize, sector + 0, 2);
    memcpy(&fsize, sector + 4, 4);
    memcpy(&nfree, sector + 8, 2);
    memcpy(free_list, sector + 12, sizeof(free_list));
    if (isize < 2 || fsize <= isize) {
        printf("ACCT_WALK_FAIL geometry isize=%d fsize=%d\n", (int)isize, (int)fsize);
        (void)v7_close(fd);
        return -1;
    }
    for (;;) {
        int32_t bno;

        nfree--;
        if (nfree < 0 || nfree >= 50) {
            printf("ACCT_WALK_FAIL nfree=%d at count=%d\n", (int)nfree, (int)count);
            (void)v7_close(fd);
            return -1;
        }
        bno = free_list[nfree];
        if (bno == 0) {
            break;
        }
        if (bno < isize || bno >= fsize) {
            printf("ACCT_WALK_FAIL bno=%d isize=%d fsize=%d count=%d\n",
                   (int)bno, (int)isize, (int)fsize, (int)count);
            (void)v7_close(fd);
            return -1;
        }
        count++;
        if (++hops > 40000U) {
            printf("ACCT_WALK_FAIL loops\n");
            (void)v7_close(fd);
            return -1;
        }
        if (nfree <= 0) {
            int32_t phraseek = (int32_t)bno * 512;
            if (v7_lseek(fd, phraseek, 0) != phraseek ||
                read_full(fd, chain, 512) != 512) {
                printf("ACCT_WALK_FAIL chain read bno=%d\n", (int)bno);
                (void)v7_close(fd);
                return -1;
            }
            memcpy(&nfree, chain + 0, 2);
            memcpy(free_list, chain + 4, sizeof(free_list));
        }
    }
    (void)v7_close(fd);
    *ok = 1;
    return count;
}

static void create_pattern_file(const char *path, unsigned blocks, unsigned seed)
{
    uint8_t block[512];
    unsigned i;
    int fd = v7_creat(path, 0644);

    if (fd < 0) {
        fail(path, fd, v7_errno);
        return;
    }
    for (i = 0; i < blocks; i++) {
        fill_pattern(block, seed + i);
        if (write_full(fd, block, 512) != 512) {
            fail("pattern write", -1, v7_errno);
            break;
        }
    }
    (void)v7_close(fd);
}

static int run_accounting(void)
{
    char name[64];
    int ok;
    int32_t before;
    int32_t during;
    int32_t after;
    int32_t again;
    unsigned i;
    const unsigned nfiles = 8U;
    const unsigned blocks = 20U; /* 10 direct + 10 single-indirect => +1 indirect block */

    before = free_block_count(&ok);
    if (!ok) {
        printf("FAIL accounting baseline free list walk\n");
        printf("FSPROBE_ACCOUNTING_FAILED 1\n");
        return 1;
    }
    for (i = 0; i < nfiles; i++) {
        int n = snprintf(name, sizeof(name), FSP_DIR "/acct%u", i);
        (void)n;
        create_pattern_file(name, blocks, i);
    }
    during = free_block_count(&ok);
    if (!ok) {
        printf("FAIL accounting post-create free list walk\n");
        failures++;
    } else {
        int32_t used = before - during;
        int32_t expected = (int32_t)(nfiles * (blocks + 1U));
        printf("FSPROBE_ACCT free_before=%d free_after=%d delta=%d expected=%d\n",
               (int)before, (int)during, (int)used, (int)expected);
        if (used == expected) {
            pass("allocated block count matches files + indirect block");
        } else {
            printf("FAIL allocated block accounting\n");
            failures++;
        }
    }
    for (i = 0; i < nfiles; i++) {
        (void)snprintf(name, sizeof(name), FSP_DIR "/acct%u", i);
        expect_ok("unlink accounting file", v7_unlink(name));
    }
    after = free_block_count(&ok);
    if (!ok) {
        printf("FAIL accounting post-delete free list walk\n");
        failures++;
    } else if (after == before) {
        pass("free block count restored after delete cycle");
    } else {
        printf("FAIL free block count before=%d after=%d\n", (int)before, (int)after);
        failures++;
    }

    /* A second create/delete cycle must stay consistent. */
    for (i = 0; i < nfiles; i++) {
        (void)snprintf(name, sizeof(name), FSP_DIR "/acct%u", i);
        create_pattern_file(name, blocks, 100U + i);
    }
    for (i = 0; i < nfiles; i++) {
        (void)snprintf(name, sizeof(name), FSP_DIR "/acct%u", i);
        (void)v7_unlink(name);
    }
    again = free_block_count(&ok);
    if (ok && again == before) {
        pass("free block count stable after second cycle");
    } else {
        printf("FAIL second cycle free count before=%d again=%d ok=%d\n",
               (int)before, (int)again, ok);
        failures++;
    }

    /* Churn directory entries and small files to exercise inode reuse. */
    for (i = 0; i < 40U; i++) {
        int fd;
        (void)snprintf(name, sizeof(name), FSP_DIR "/churn%u", i % 4U);
        (void)v7_unlink(name);
        fd = v7_creat(name, 0644);
        if (fd >= 0) {
            (void)write_full(fd, "c", 1);
            (void)v7_close(fd);
        }
    }
    for (i = 0; i < 4U; i++) {
        (void)snprintf(name, sizeof(name), FSP_DIR "/churn%u", i);
        (void)v7_unlink(name);
    }
    after = free_block_count(&ok);
    if (ok && after == before) {
        pass("free block count stable after inode churn");
    } else {
        printf("FAIL churn free count before=%d after=%d ok=%d\n",
               (int)before, (int)after, ok);
        failures++;
    }

    if (failures == 0) {
        printf("FSPROBE_ACCOUNTING_OK\n");
        return 0;
    }
    printf("FSPROBE_ACCOUNTING_FAILED %d\n", failures);
    return 1;
}

static int run_persist_write(void)
{
    int fd;
    int rc;

    fd = v7_creat(FSP_DIR "/persist-root", 0644);
    if (fd < 0) {
        fail("creat persist-root", fd, v7_errno);
    } else {
        rc = write_full(fd, "ROOT-PERSIST-MARKER\n", 20);
        (void)v7_close(fd);
        expect_int("persist-root write", rc, 20);
    }
    fd = v7_creat("/usr/tmp/persist-usr", 0644);
    if (fd < 0) {
        fail("creat persist-usr", fd, v7_errno);
    } else {
        rc = write_full(fd, "USR-PERSIST-MARKER\n", 19);
        (void)v7_close(fd);
        expect_int("persist-usr write", rc, 19);
    }
    if (failures == 0) {
        printf("FSPROBE_PERSIST_WRITE_OK\n");
        return 0;
    }
    printf("FSPROBE_PERSIST_WRITE_FAILED %d\n", failures);
    return 1;
}

static void read_expect(const char *path, const char *expected, const char *label)
{
    char buffer[64];
    int fd = v7_open(path, V7_O_RDONLY);
    int rc;

    if (fd < 0) {
        fail(label, fd, v7_errno);
        return;
    }
    memset(buffer, 0, sizeof(buffer));
    rc = read_full(fd, buffer, (int)strlen(expected));
    (void)v7_close(fd);
    if (rc == (int)strlen(expected) && strcmp(buffer, expected) == 0) {
        pass(label);
    } else {
        printf("FAIL %s rc=%d got=%s\n", label, rc, buffer);
        failures++;
    }
}

static int run_persist_read(void)
{
    read_expect(FSP_DIR "/persist-root", "ROOT-PERSIST-MARKER\n", "persist root readback");
    read_expect("/usr/tmp/persist-usr", "USR-PERSIST-MARKER\n", "persist usr readback");
    if (failures == 0) {
        printf("FSPROBE_PERSIST_READ_OK\n");
        return 0;
    }
    printf("FSPROBE_PERSIST_READ_FAILED %d\n", failures);
    return 1;
}

static int run_write_target(void)
{
    int fd = v7_creat("/usr/tmp/target", 0644);
    int rc;

    if (fd < 0) {
        fail("creat target", fd, v7_errno);
        return 1;
    }
    rc = write_full(fd, "CORRUPTME-0123456789DATA\n", 25);
    (void)v7_close(fd);
    if (rc == 25) {
        pass("target written");
        printf("FSPROBE_TARGET_WRITTEN\n");
        return 0;
    }
    printf("FSPROBE_TARGET_WRITE_FAILED\n");
    return 1;
}

static int run_read_target(void)
{
    char buffer[64];
    int fd = v7_open("/usr/tmp/target", V7_O_RDONLY);
    int rc;

    if (fd < 0) {
        printf("FSPROBE_TARGET_READ_ERR %d %d\n", fd, v7_errno);
        return 1;
    }
    memset(buffer, 0, sizeof(buffer));
    rc = read_full(fd, buffer, 25);
    (void)v7_close(fd);
    printf("FSPROBE_TARGET_CONTENT rc=%d data=%s\n", rc, buffer);
    if (rc == 25 && strcmp(buffer, "CORRUPTME-0123456789DATA\n") == 0) {
        printf("FSPROBE_TARGET_UNCHANGED\n");
        return 0;
    }
    printf("FSPROBE_TARGET_CHANGED\n");
    return 0;
}

static int run_write_trunc_target(void)
{
    int fd = v7_creat("/usr/tmp/trunc-target", 0644);
    int rc;

    if (fd < 0) {
        fail("creat trunc-target", fd, v7_errno);
        return 1;
    }
    rc = write_full(fd, "TRUNCATEME-USR-TARGET-0123456789\n", 33);
    (void)v7_close(fd);
    if (rc == 33) {
        printf("FSPROBE_TRUNC_TARGET_WRITTEN\n");
        return 0;
    }
    printf("FSPROBE_TRUNC_TARGET_FAILED\n");
    return 1;
}

static int run_read_trunc_target(void)
{
    char buffer[64];
    int fd = v7_open("/usr/tmp/trunc-target", V7_O_RDONLY);
    int rc;
    int err = 0;

    if (fd < 0) {
        printf("FSPROBE_TRUNC_READ open_rc=%d errno=%d\n", fd, v7_errno);
        return 0;
    }
    memset(buffer, 0, sizeof(buffer));
    rc = v7_read(fd, buffer, 33);
    err = v7_errno;
    (void)v7_close(fd);
    printf("FSPROBE_TRUNC_READ rc=%d errno=%d\n", rc, err);
    if (rc < 0 && err == V7_EIO) {
        printf("FSPROBE_TRUNC_EIO_OK\n");
        return 0;
    }
    if (rc == 33 && strcmp(buffer, "TRUNCATEME-USR-TARGET-0123456789\n") == 0) {
        printf("FSPROBE_TRUNC_UNEXPECTED_OK\n");
        return 1;
    }
    printf("FSPROBE_TRUNC_PARTIAL rc=%d\n", rc);
    return 1;
}

static int run_crash_write(void)
{
    const char *path = "/usr/tmp/crash";
    uint8_t block[512];
    int fd;
    unsigned i;

    fd = v7_creat(path, 0644);
    if (fd < 0) {
        fail("creat crash", fd, v7_errno);
        return 1;
    }
    memset(block, 0xa5, sizeof(block));
    for (i = 0; i < 400U; i++) {
        if (write_full(fd, block, 512) != 512) {
            printf("FSPROBE_CRASH_WRITE_ERR errno=%d\n", v7_errno);
            (void)v7_close(fd);
            return 1;
        }
    }
    /* No close/sync: the runner kills QEMU here to simulate an interrupted write. */
    printf("FSPROBE_CRASH_WRITING\n");
    for (;;) {
    }
}

static int run_crash_check(void)
{
    struct v7_stat st;
    int fd;
    int rc = v7_stat("/usr/tmp/crash", &st);

    if (rc < 0) {
        printf("FSPROBE_CRASH_FILE unavailable errno=%d\n", v7_errno);
    } else {
        printf("FSPROBE_CRASH_FILE size=%d\n", (int)st.st_size);
    }
    fd = v7_creat(FSP_DIR "/crash-after", 0644);
    if (fd >= 0) {
        int wr = write_full(fd, "after-crash", 11);
        (void)v7_close(fd);
        if (wr == 11) {
            pass("write after crash recovery");
        } else {
            fail("write after crash recovery", wr, v7_errno);
        }
    } else {
        fail("creat after crash recovery", fd, v7_errno);
    }
    (void)v7_unlink(FSP_DIR "/crash-after");
    printf("FSPROBE_CRASH_CHECKED\n");
    return failures == 0 ? 0 : 1;
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        printf("usage: fsprobe basic|fill|accounting|persist-write|persist-read|"
               "write-target|read-target|write-trunc|read-trunc|crash-write|crash-check\n");
        return 2;
    }
    if (strcmp(argv[1], "basic") == 0) {
        return run_basic();
    }
    if (strcmp(argv[1], "fill") == 0) {
        return run_fill();
    }
    if (strcmp(argv[1], "accounting") == 0) {
        return run_accounting();
    }
    if (strcmp(argv[1], "persist-write") == 0) {
        return run_persist_write();
    }
    if (strcmp(argv[1], "persist-read") == 0) {
        return run_persist_read();
    }
    if (strcmp(argv[1], "write-target") == 0) {
        return run_write_target();
    }
    if (strcmp(argv[1], "read-target") == 0) {
        return run_read_target();
    }
    if (strcmp(argv[1], "write-trunc") == 0) {
        return run_write_trunc_target();
    }
    if (strcmp(argv[1], "read-trunc") == 0) {
        return run_read_trunc_target();
    }
    if (strcmp(argv[1], "crash-write") == 0) {
        return run_crash_write();
    }
    if (strcmp(argv[1], "crash-check") == 0) {
        return run_crash_check();
    }
    printf("unknown command %s\n", argv[1]);
    return 2;
}
