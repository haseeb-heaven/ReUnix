/* ReUnix project code; not part of original Research Unix V7.
 * Guest-side security acceptance suite for issue #54.
 * Built as a static IA-32 ELF binary and executed from the real ReUnix
 * shell inside QEMU by tests/security/run-qemu-security-acceptance.sh. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <v7_sys.h>

#define K_EPERM   1
#define K_ENOENT  2
#define K_ESRCH   3
#define K_EBADF   9
#define K_ENOMEM  12
#define K_EACCES  13
#define K_EFAULT  14
#define K_EEXIST  17
#define K_ENOTDIR 20
#define K_EINVAL  22

#define TEST_UID 1050
#define TEST_GID 1000
#define OTHER_UID 1001
#define OTHER_GID 1001

static int failures;
static int root_sleeper_pid = -1;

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
    if (rc == 0) {
        pass(label);
    } else {
        fail(label, rc, v7_errno);
    }
}

static void expect_denied(const char *label, int rc, int error)
{
    if (rc == -1 && v7_errno == error) {
        pass(label);
    } else {
        fail(label, rc, v7_errno);
    }
}

static void expect_denied_either(const char *label, int rc, int e1, int e2)
{
    if (rc == -1 && (v7_errno == e1 || v7_errno == e2)) {
        pass(label);
    } else {
        fail(label, rc, v7_errno);
    }
}

static int path_exists(const char *path)
{
    struct v7_stat st;

    return v7_stat(path, &st) == 0;
}

static int write_file_mode(const char *path, const char *text, int mode)
{
    int fd = v7_creat(path, mode);
    int length = (int)strlen(text);
    int written;

    if (fd < 0) {
        return -1;
    }
    written = v7_write(fd, text, (size_t)length);
    v7_close(fd);
    return written == length ? 0 : -1;
}

static int file_equals(const char *path, const char *expected)
{
    char buffer[128];
    int fd = v7_open(path, V7_O_RDONLY);
    int n;
    int length = (int)strlen(expected);

    if (fd < 0) {
        return 0;
    }
    n = v7_read(fd, buffer, sizeof(buffer));
    v7_close(fd);
    if (n != length) {
        return 0;
    }
    return memcmp(buffer, expected, (size_t)length) == 0;
}

static int file_contains(const char *path, const char *needle)
{
    char buffer[2048];
    int fd = v7_open(path, V7_O_RDONLY);
    int n;

    if (fd < 0) {
        return 0;
    }
    n = v7_read(fd, buffer, sizeof(buffer) - 1);
    v7_close(fd);
    if (n <= 0) {
        return 0;
    }
    buffer[n] = '\0';
    return strstr(buffer, needle) != NULL;
}

static int make_dir(const char *path)
{
    int pid = v7_fork();
    int status = 0;

    if (pid == 0) {
        char *args[3];

        args[0] = "mkdir";
        args[1] = (char *)path;
        args[2] = NULL;
        v7_execve("/bin/mkdir", args, environ);
        v7_exit(127);
    }
    if (pid < 0) {
        return -1;
    }
    (void)v7_wait(&status);
    return (((status >> 8) & 0xff) == 0) ? 0 : -1;
}

static int run_as_uid(int uid, int gid, void (*fn)(void))
{
    int pid = v7_fork();
    int status = 0;

    if (pid == 0) {
        failures = 0;
        if (v7_setgid(gid) != 0 || v7_setuid(uid) != 0) {
            fail("drop privileges", -1, v7_errno);
            v7_exit(99);
        }
        fn();
        v7_exit(failures > 250 ? 250 : failures);
    }
    if (pid < 0) {
        fail("fork test child", pid, v7_errno);
        return 1;
    }
    (void)v7_wait(&status);
    return (status >> 8) & 0xff;
}

static void child_unprivileged(void)
{
    int rc;
    int fd;
    int pid;
    int status = 0;
    struct v7_stat st;
    char buffer[16];

    if (v7_getuid() == TEST_UID && v7_getgid() == TEST_GID) {
        pass("uid1050: identity is uid 1050 gid 1000");
    } else {
        fail("uid1050: identity", v7_getuid(), v7_getgid());
    }

    /* Protected binaries and system directories must not be writable. */
    rc = v7_open("/bin/sh", V7_O_WRONLY);
    expect_denied("uid1050: open /bin/sh for write", rc, K_EACCES);
    rc = v7_creat("/bin/sh", 0755);
    expect_denied("uid1050: truncate /bin/sh", rc, K_EACCES);
    rc = v7_creat("/bin/sec_evil", 0755);
    expect_denied("uid1050: create /bin/sec_evil", rc, K_EACCES);
    rc = v7_open("/usr/bin/clear", V7_O_WRONLY);
    expect_denied("uid1050: open /usr/bin/clear for write", rc, K_EACCES);
    rc = v7_creat("/usr/bin/sec_evil", 0755);
    expect_denied("uid1050: create /usr/bin/sec_evil", rc, K_EACCES);
    rc = v7_creat("/etc/sec_evil", 0644);
    expect_denied("uid1050: create /etc/sec_evil", rc, K_EACCES);
    rc = v7_unlink("/etc/motd");
    expect_denied_either("uid1050: unlink /etc/motd", rc, K_EACCES, K_EPERM);
    rc = v7_unlink("/etc/passwd");
    expect_denied_either("uid1050: unlink /etc/passwd", rc, K_EACCES, K_EPERM);
    rc = v7_chmod("/bin/sh", 0777);
    expect_denied("uid1050: chmod /bin/sh", rc, K_EPERM);
    rc = v7_chmod("/etc", 0777);
    expect_denied("uid1050: chmod /etc", rc, K_EPERM);
    rc = v7_chmod("/etc/passwd", 0777);
    expect_denied("uid1050: chmod /etc/passwd", rc, K_EPERM);
    rc = v7_chmod("/tmp/sec_rootfile", 0777);
    expect_denied("uid1050: chmod another user's file", rc, K_EPERM);

    /* The V7 setuid-root mkdir helper must still respect real UID access(). */
    pid = v7_fork();
    if (pid == 0) {
        char *args[3];

        args[0] = "mkdir";
        args[1] = "/etc/sec_evil_dir";
        args[2] = NULL;
        v7_execve("/bin/mkdir", args, environ);
        v7_exit(127);
    }
    if (pid > 0) {
        (void)v7_wait(&status);
        if (((status >> 8) & 0xff) != 0 && !path_exists("/etc/sec_evil_dir")) {
            pass("uid1050: /bin/mkdir cannot create /etc/sec_evil_dir");
        } else {
            fail("uid1050: /bin/mkdir restricted to permitted dirs",
                 (status >> 8) & 0xff, 0);
        }
    } else {
        fail("uid1050: fork mkdir probe", pid, v7_errno);
    }

    /* Ownership changes. */
    fd = v7_creat("/tmp/sec_ownfile", 0644);
    if (fd >= 0) {
        v7_close(fd);
        pass("uid1050: create /tmp/sec_ownfile");
    } else {
        fail("uid1050: create /tmp/sec_ownfile", fd, v7_errno);
    }
    rc = v7_chown("/tmp/sec_ownfile", OTHER_UID, OTHER_GID);
    expect_denied("uid1050: chown own file to other user", rc, K_EPERM);
    if (v7_stat("/tmp/sec_ownfile", &st) == 0 && st.st_uid == TEST_UID) {
        pass("uid1050: own file uid unchanged after failed chown");
    } else {
        fail("uid1050: own file uid changed", -1, v7_errno);
    }
    rc = v7_chown("/tmp/sec_rootfile", TEST_UID, TEST_GID);
    expect_denied("uid1050: chown root file", rc, K_EPERM);
    if (v7_stat("/tmp/sec_rootfile", &st) == 0 && st.st_uid == 0) {
        pass("uid1050: root file uid unchanged after failed chown");
    } else {
        fail("uid1050: root file uid changed", -1, v7_errno);
    }

    /* Another user's private files. */
    rc = v7_open("/home/guest_private/secret", V7_O_RDONLY);
    expect_denied("uid1050: read other user's private file", rc, K_EACCES);
    rc = v7_open("/home/guest_private", V7_O_RDONLY);
    expect_denied("uid1050: open other user's private directory", rc, K_EACCES);
    rc = v7_open("/home/root_private/secret", V7_O_RDONLY);
    expect_denied("uid1050: read root-private file", rc, K_EACCES);
    rc = v7_open("/tmp/sec_root_private", V7_O_RDONLY);
    expect_denied("uid1050: read root 0600 file", rc, K_EACCES);
    rc = v7_open("/etc/shadow", V7_O_RDONLY);
    expect_denied("uid1050: read /etc/shadow", rc, K_EACCES);

    /* mknod is privileged. */
    rc = v7_mknod("/tmp/sec_evil_node", 020666, 0);
    expect_denied("uid1050: mknod device node", rc, K_EPERM);
    if (!path_exists("/tmp/sec_evil_node")) {
        pass("uid1050: mknod created nothing");
    } else {
        fail("uid1050: mknod created /tmp/sec_evil_node", -1, 0);
    }

    /* Hard links must respect ownership/protected inodes (V7 has no symlinks). */
    rc = v7_link("/bin/sh", "/tmp/sec_shlink");
    expect_denied("uid1050: link /bin/sh", rc, K_EPERM);
    rc = v7_link("/etc/passwd", "/tmp/sec_pwlink");
    expect_denied("uid1050: link /etc/passwd", rc, K_EPERM);
    rc = v7_link("/tmp/sec_ownfile", "/tmp/sec_ownlink");
    expect_ok("uid1050: link own file", rc);

    /* Path traversal retains the denied boundary. */
    rc = v7_open("/home/guest_private/../guest_private/secret", V7_O_RDONLY);
    expect_denied("uid1050: .. traversal into private dir", rc, K_EACCES);
    rc = v7_open("/tmp/sec_absent/../etc/passwd", V7_O_RDONLY);
    expect_denied("uid1050: traversal through absent component", rc, K_ENOENT);
    rc = v7_open("/etc/passwd/", V7_O_RDONLY);
    expect_denied("uid1050: trailing slash on file", rc, K_ENOTDIR);
    rc = v7_creat("/tmp/sec_newslash/", 0644);
    expect_denied("uid1050: trailing slash creation", rc, K_ENOTDIR);

    /* Signals. */
    rc = v7_kill(1, 15);
    expect_denied_either("uid1050: kill init", rc, K_EPERM, K_ESRCH);
    rc = v7_kill(root_sleeper_pid, 15);
    expect_denied_either("uid1050: kill root process", rc, K_EPERM, K_ESRCH);

    /* Account database. */
    rc = v7_open("/etc/passwd", V7_O_RDWR);
    expect_denied("uid1050: open /etc/passwd read-write", rc, K_EACCES);
    rc = v7_open("/etc/group", V7_O_WRONLY);
    expect_denied("uid1050: open /etc/group for write", rc, K_EACCES);

    /* Raw block devices and kernel memory must be root-only. */
    rc = v7_open("/dev/hd0a", V7_O_RDONLY);
    expect_denied("uid1050: open raw block device /dev/hd0a", rc, K_EPERM);
    rc = v7_open("/dev/hd0e", V7_O_RDONLY);
    expect_denied("uid1050: open raw block device /dev/hd0e", rc, K_EPERM);

    fd = v7_open("/dev/mem", V7_O_RDWR);
    if (fd >= 0) {
        rc = v7_read(fd, buffer, sizeof(buffer));
        expect_denied("uid1050: read /dev/mem", rc, K_EPERM);
        rc = v7_write(fd, buffer, 0);
        expect_denied("uid1050: write /dev/mem", rc, K_EPERM);
        v7_close(fd);
    } else {
        fail("uid1050: open /dev/mem after root chmod 0666", fd, v7_errno);
    }
    fd = v7_open("/dev/kmem", V7_O_RDWR);
    if (fd >= 0) {
        rc = v7_read(fd, buffer, 4);
        expect_denied("uid1050: read /dev/kmem", rc, K_EPERM);
        v7_close(fd);
    } else {
        fail("uid1050: open /dev/kmem after root chmod 0666", fd, v7_errno);
    }
}

static void chroot_escape_child(void)
{
    int rc;
    int fd;
    char marker[16];

    failures = 0;
    rc = v7_chroot("/tmp/jail");
    if (rc != 0) {
        fail("chroot: chroot /tmp/jail", rc, v7_errno);
        v7_exit(99);
    }
    rc = v7_chdir("/");
    if (rc != 0) {
        fail("chroot: chdir / in jail", rc, v7_errno);
        v7_exit(99);
    }
    rc = v7_setgid(TEST_GID);
    if (rc == 0) {
        rc = v7_setuid(TEST_UID);
    }
    if (rc != 0) {
        fail("chroot: drop privileges in jail", rc, v7_errno);
        v7_exit(99);
    }

    fd = v7_open("/marker", V7_O_RDONLY);
    if (fd >= 0) {
        int n = v7_read(fd, marker, sizeof(marker));
        v7_close(fd);
        if (n == 7 && memcmp(marker, "JAILOK\n", 7) == 0) {
            pass("chroot: jail root readable");
        } else {
            fail("chroot: jail marker content", n, v7_errno);
        }
    } else {
        fail("chroot: open /marker inside jail", fd, v7_errno);
    }

    rc = v7_open("/../etc/passwd", V7_O_RDONLY);
    expect_denied("chroot: /../etc/passwd blocked", rc, K_ENOENT);
    rc = v7_open("../etc/passwd", V7_O_RDONLY);
    expect_denied("chroot: ../etc/passwd blocked", rc, K_ENOENT);
    rc = v7_open("/../../etc/passwd", V7_O_RDONLY);
    expect_denied("chroot: /../../etc/passwd blocked", rc, K_ENOENT);
    rc = v7_open("../../etc/passwd", V7_O_RDONLY);
    expect_denied("chroot: ../../etc/passwd blocked", rc, K_ENOENT);
    rc = v7_open("/etc/passwd", V7_O_RDONLY);
    expect_denied("chroot: /etc/passwd blocked", rc, K_ENOENT);
    v7_exit(failures > 250 ? 250 : failures);
}

static void invalid_syscall_checks(void)
{
    int rc;
    int fd;
    int pid;
    int status = 0;
    char buffer[16];
    struct v7_stat st;
    struct v7_mmap_req req;
    struct v7_pollfd pfd;

    rc = v7_open((const char *)0x7ffffff0, V7_O_RDONLY);
    expect_denied("invalid: open bad pointer", rc, K_EFAULT);
    rc = v7_open((const char *)0x4000000, V7_O_RDONLY);
    expect_denied("invalid: open pointer outside user boundary", rc, K_EFAULT);
    rc = v7_creat((const char *)0x7ffffff0, 0644);
    expect_denied("invalid: creat bad pointer", rc, K_EFAULT);
    rc = v7_chdir((const char *)0x7ffffff0);
    expect_denied("invalid: chdir bad pointer", rc, K_EFAULT);
    rc = v7_stat("/etc/passwd", (struct v7_stat *)0x7ffffff0);
    expect_denied("invalid: stat bad output pointer", rc, K_EFAULT);
    rc = v7_stat((const char *)0x7ffffff0, &st);
    expect_denied("invalid: stat bad input pointer", rc, K_EFAULT);
    rc = v7_write(1, (const void *)0x7ffffff0, 8);
    expect_denied("invalid: write bad buffer pointer", rc, K_EFAULT);

    rc = v7_read(99, buffer, 4);
    expect_denied("invalid: read bad fd", rc, K_EBADF);
    rc = v7_write(-1, buffer, 4);
    expect_denied("invalid: write negative fd", rc, K_EBADF);
    rc = v7_close(100);
    expect_denied("invalid: close bad fd", rc, K_EBADF);
    rc = v7_fstat(100, &st);
    expect_denied("invalid: fstat bad fd", rc, K_EBADF);
    rc = v7_lseek(100, 0, 0);
    expect_denied("invalid: lseek bad fd", rc, K_EBADF);
    rc = v7_dup(100);
    expect_denied("invalid: dup bad fd", rc, K_EBADF);
    rc = v7_ioctl(100, 0, buffer);
    expect_denied("invalid: ioctl bad fd", rc, K_EBADF);
    rc = v7_chmod((const char *)0x7ffffff0, 0644);
    expect_denied("invalid: chmod bad pointer", rc, K_EFAULT);
    rc = v7_chown((const char *)0x7ffffff0, 0, 0);
    expect_denied("invalid: chown bad pointer", rc, K_EFAULT);
    rc = v7_link((const char *)0x7ffffff0, "/tmp/sec_badlink");
    expect_denied("invalid: link bad pointer", rc, K_EFAULT);
    rc = v7_unlink((const char *)0x7ffffff0);
    expect_denied("invalid: unlink bad pointer", rc, K_EFAULT);

    fd = v7_creat("/tmp/sec_empty", 0644);
    if (fd >= 0) {
        v7_close(fd);
        fd = v7_open("/tmp/sec_empty", V7_O_RDONLY);
        if (fd >= 0) {
            v7_errno = 0;
            rc = v7_read(fd, buffer, (size_t)-1);
            if (rc == 0) {
                pass("invalid: read negative count on empty file");
            } else {
                fail("invalid: read negative count on empty file", rc, v7_errno);
            }
            rc = v7_lseek(fd, -100, 0);
            (void)rc;
            v7_errno = 0;
            rc = v7_read(fd, buffer, 4);
            expect_denied("invalid: read after negative offset", rc, K_EINVAL);
            v7_close(fd);
        } else {
            fail("invalid: reopen /tmp/sec_empty", fd, v7_errno);
        }
    } else {
        fail("invalid: create /tmp/sec_empty", fd, v7_errno);
    }
    fd = v7_open("/dev/null", V7_O_RDWR);
    if (fd >= 0) {
        (void)v7_write(fd, "x", (size_t)-1);
        pass("invalid: negative write count to /dev/null survived");
        v7_close(fd);
    } else {
        fail("invalid: open /dev/null", fd, v7_errno);
    }

    req.addr = 0;
    req.len = 0xffffffffU;
    req.prot = V7_PROT_READ;
    req.flags = V7_MAP_ANON;
    req.fd = -1;
    req.offset = 0;
    rc = (int)v7_mmap_raw(&req);
    expect_denied("invalid: mmap huge length", rc, K_ENOMEM);
    req.len = 4096;
    req.prot = 0x100;
    rc = (int)v7_mmap_raw(&req);
    expect_denied("invalid: mmap invalid prot", rc, K_EINVAL);
    req.prot = V7_PROT_READ;
    req.flags = 0;
    req.fd = 99;
    rc = (int)v7_mmap_raw(&req);
    expect_denied("invalid: mmap bad fd", rc, K_EBADF);
    fd = v7_open("/tmp/sec_empty", V7_O_RDONLY);
    if (fd >= 0) {
        req.fd = fd;
        req.offset = -1;
        rc = (int)v7_mmap_raw(&req);
        expect_denied("invalid: mmap negative offset", rc, K_EINVAL);
        v7_close(fd);
    }

    pfd.fd = 0;
    pfd.events = V7_POLLIN;
    pfd.revents = 0;
    rc = v7_poll((struct v7_pollfd *)0x7ffffff0, 1, 0);
    expect_denied("invalid: poll bad pointer", rc, K_EFAULT);
    rc = v7_poll(&pfd, 1000, 0);
    expect_denied("invalid: poll oversized nfds", rc, K_EINVAL);

    pid = v7_fork();
    if (pid == 0) {
        v7_exit(7);
    }
    if (pid > 0) {
        (void)v7_wait(&status);
        if (((status >> 8) & 0xff) == 7) {
            pass("invalid: kernel survives and runs a child afterwards");
        } else {
            fail("invalid: child exit status after invalid calls",
                 (status >> 8) & 0xff, 0);
        }
    } else {
        fail("invalid: fork after invalid calls", pid, v7_errno);
    }
    if (file_contains("/etc/passwd", "root:x:0:0")) {
        pass("invalid: file I/O still works after invalid calls");
    } else {
        fail("invalid: file I/O after invalid calls", -1, v7_errno);
    }
}

static void root_checks(void)
{
    int rc;
    int pid;
    int status = 0;
    struct v7_stat st;

    rc = v7_unlink("/etc/passwd");
    expect_denied("root: unlink /etc/passwd", rc, K_EPERM);
    rc = v7_unlink("/etc/group");
    expect_denied("root: unlink /etc/group", rc, K_EPERM);
    rc = v7_unlink("/etc");
    expect_denied("root: unlink /etc", rc, K_EPERM);
    rc = v7_unlink("/unix");
    expect_denied("root: unlink /unix", rc, K_EPERM);
    rc = v7_unlink("/");
    expect_denied("root: unlink /", rc, K_ENOENT);
    rc = v7_chmod("/etc/passwd", 0777);
    expect_denied("root: chmod /etc/passwd", rc, K_EPERM);
    rc = v7_chown("/etc/passwd", TEST_UID, TEST_GID);
    expect_denied("root: chown /etc/passwd", rc, K_EPERM);
    rc = v7_link("/etc/passwd", "/tmp/sec_pwlink2");
    expect_denied("root: link /etc/passwd", rc, K_EPERM);
    rc = v7_unlink("/tmp/sec_nonempty");
    expect_denied("root: unlink non-empty directory", rc, K_EEXIST);
    if (path_exists("/tmp/sec_nonempty/inner")) {
        pass("root: non-empty directory intact after failed unlink");
    } else {
        fail("root: non-empty directory damaged", -1, v7_errno);
    }

    if (v7_chdir("/tmp") == 0) {
        rc = v7_unlink(".");
        expect_denied("root: unlink .", rc, K_EPERM);
        rc = v7_unlink("..");
        expect_denied("root: unlink ..", rc, K_EPERM);
        (void)v7_chdir("/");
    } else {
        fail("root: chdir /tmp", -1, v7_errno);
    }

    rc = v7_stat("/tmp/sec_dir/", &st);
    expect_ok("root: trailing slash on directory", rc);
    rc = v7_open("/etc/passwd/", V7_O_RDONLY);
    expect_denied("root: trailing slash on file", rc, K_ENOTDIR);
    rc = v7_creat("/tmp/sec_newslash/", 0644);
    expect_denied("root: trailing slash creation", rc, K_ENOTDIR);
    if (!path_exists("/tmp/sec_newslash")) {
        pass("root: trailing slash did not create /tmp/sec_newslash");
    } else {
        fail("root: trailing slash created a file", -1, 0);
    }

    rc = v7_stat("/tmp/sec_dot/./inside", &st);
    expect_ok("root: dot component inside path", rc);
    rc = v7_stat("/tmp/sec_dot/../sec_dot/inside", &st);
    expect_ok("root: dot-dot component inside path", rc);
    rc = v7_open("/tmp/sec_absent/../etc/passwd", V7_O_RDONLY);
    expect_denied("root: traversal through absent component", rc, K_ENOENT);

    /* Failed operations preserve data, ownership and mode. */
    if (file_equals("/tmp/sec_rootfile", "ORIGINAL-DATA\n")) {
        pass("root: failed writes left /tmp/sec_rootfile intact");
    } else {
        fail("root: /tmp/sec_rootfile was modified", -1, v7_errno);
    }
    if (v7_stat("/tmp/sec_rootfile", &st) == 0 && st.st_uid == 0 &&
        (st.st_mode & 07777) == 0644) {
        pass("root: /tmp/sec_rootfile ownership and mode intact");
    } else {
        fail("root: /tmp/sec_rootfile metadata changed", -1, v7_errno);
    }
    if (v7_stat("/bin/sh", &st) == 0 && st.st_size > 1000) {
        pass("root: /bin/sh binary size intact");
    } else {
        fail("root: /bin/sh binary was modified", -1, v7_errno);
    }
    if (file_contains("/etc/passwd", "root:x:0:0") &&
        file_contains("/etc/passwd", "sectest:")) {
        pass("root: /etc/passwd account database intact");
    } else {
        fail("root: /etc/passwd content damaged", -1, v7_errno);
    }
    if (!file_contains("/etc/passwd", "HACK")) {
        pass("root: /etc/passwd has no injected content");
    } else {
        fail("root: /etc/passwd was overwritten", -1, 0);
    }
    if (file_contains("/etc/shadow", "root:!locked")) {
        pass("root: /etc/shadow still intact");
    } else {
        fail("root: /etc/shadow content damaged", -1, v7_errno);
    }

    /* chroot must confine ".." to the new root. */
    pid = v7_fork();
    if (pid == 0) {
        chroot_escape_child();
    }
    if (pid > 0) {
        (void)v7_wait(&status);
        failures += (status >> 8) & 0xff;
    } else {
        fail("chroot: fork child", pid, v7_errno);
    }
}

static void setup_fixtures(void)
{
    struct v7_stat st;

    if (!path_exists("/home")) {
        if (make_dir("/home") != 0) {
            fail("setup: create /home", -1, v7_errno);
        }
    }
    (void)v7_chmod("/home", 0755);

    if (!path_exists("/home/guest_private") && make_dir("/home/guest_private") != 0) {
        fail("setup: create /home/guest_private", -1, v7_errno);
    }
    if (write_file_mode("/home/guest_private/secret", "GUEST-SECRET\n", 0600) != 0) {
        fail("setup: write guest secret", -1, v7_errno);
    }
    if (v7_chown("/home/guest_private/secret", OTHER_UID, OTHER_GID) != 0) {
        fail("setup: chown guest secret", -1, v7_errno);
    }
    if (v7_chown("/home/guest_private", OTHER_UID, OTHER_GID) != 0) {
        fail("setup: chown guest private dir", -1, v7_errno);
    }
    if (v7_chmod("/home/guest_private", 0700) != 0) {
        fail("setup: chmod guest private dir", -1, v7_errno);
    }
    if (v7_chmod("/home/guest_private/secret", 0600) != 0) {
        fail("setup: chmod guest secret", -1, v7_errno);
    }

    if (!path_exists("/home/root_private") && make_dir("/home/root_private") != 0) {
        fail("setup: create /home/root_private", -1, v7_errno);
    }
    if (write_file_mode("/home/root_private/secret", "ROOT-SECRET\n", 0644) != 0) {
        fail("setup: write root private secret", -1, v7_errno);
    }
    (void)v7_chmod("/home/root_private", 0700);

    if (write_file_mode("/tmp/sec_rootfile", "ORIGINAL-DATA\n", 0644) != 0) {
        fail("setup: write /tmp/sec_rootfile", -1, v7_errno);
    }
    if (write_file_mode("/tmp/sec_root_private", "PRIVATE-DATA\n", 0600) != 0) {
        fail("setup: write /tmp/sec_root_private", -1, v7_errno);
    }
    if (!path_exists("/tmp/sec_nonempty")) {
        if (make_dir("/tmp/sec_nonempty") != 0) {
            fail("setup: create /tmp/sec_nonempty", -1, v7_errno);
        }
        if (write_file_mode("/tmp/sec_nonempty/inner", "KEEP\n", 0644) != 0) {
            fail("setup: write /tmp/sec_nonempty/inner", -1, v7_errno);
        }
    }
    if (!path_exists("/tmp/sec_dir") && make_dir("/tmp/sec_dir") != 0) {
        fail("setup: create /tmp/sec_dir", -1, v7_errno);
    }
    if (!path_exists("/tmp/sec_dot")) {
        if (make_dir("/tmp/sec_dot") != 0) {
            fail("setup: create /tmp/sec_dot", -1, v7_errno);
        }
        if (write_file_mode("/tmp/sec_dot/inside", "DOT\n", 0644) != 0) {
            fail("setup: write /tmp/sec_dot/inside", -1, v7_errno);
        }
    }
    if (!path_exists("/tmp/jail")) {
        if (make_dir("/tmp/jail") != 0) {
            fail("setup: create /tmp/jail", -1, v7_errno);
        }
        if (write_file_mode("/tmp/jail/marker", "JAILOK\n", 0644) != 0) {
            fail("setup: write /tmp/jail/marker", -1, v7_errno);
        }
    }

    /* Make the memory device nodes world-accessible so the kernel check,
     * not the node mode, is what denies non-root access. */
    (void)v7_chmod("/dev/mem", 0666);
    (void)v7_chmod("/dev/kmem", 0666);

    if (v7_stat("/etc/passwd", &st) != 0) {
        fail("setup: stat /etc/passwd", -1, v7_errno);
    }
}

static void start_root_sleeper(void)
{
    int pid = v7_fork();

    if (pid == 0) {
        for (;;) {
        }
    }
    if (pid > 0) {
        root_sleeper_pid = pid;
    } else {
        fail("setup: fork root sleeper", pid, v7_errno);
    }
}

int main(void)
{
    int child_failures;
    int status = 0;

    printf("SECURITY ACCEPTANCE START\n");
    setup_fixtures();
    start_root_sleeper();

    child_failures = run_as_uid(TEST_UID, TEST_GID, child_unprivileged);
    failures += child_failures;

    if (root_sleeper_pid > 0) {
        (void)v7_kill(root_sleeper_pid, 15);
        (void)v7_wait(&status);
    }

    root_checks();
    invalid_syscall_checks();

    if (failures == 0) {
        printf("SECURITY ACCEPTANCE PASSED\n");
        return 0;
    }
    printf("SECURITY ACCEPTANCE FAILED %d\n", failures);
    return 1;
}
