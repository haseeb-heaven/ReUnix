/* ReUnix project code; not part of original Research Unix V7.
 * Guest-side security regression checks for issue #54.
 * Run inside ReUnix by tests/kernel/run-qemu-security-tests.sh. */

#include <stdio.h>

#include <v7_sys.h>
#include "reunix/v7_devices.h"

static int failures;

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

static int proc_nice(int pid)
{
    struct reunix_proc_table table;
    int fd = v7_open("/dev/fb0", V7_O_RDONLY);

    if (fd < 0 || v7_ioctl(fd, REUNIX_FB_IOCTL_GET_PROCS, &table) != 0) {
        return -999;
    }
    v7_close(fd);
    for (unsigned int i = 0; i < table.count; i++) {
        if (table.entries[i].pid == pid) {
            return (int)table.entries[i].nice;
        }
    }
    return -999;
}

int main(void)
{
    int rc;
    int child;
    int status = 0;
    int nice_value;

    /* Destructive filesystem operations on protected objects. */
    rc = v7_unlink("/etc/passwd");
    expect_denied("unlink /etc/passwd", rc, 1);
    rc = v7_unlink("/etc/group");
    expect_denied("unlink /etc/group", rc, 1);
    rc = v7_unlink("/unix");
    expect_denied("unlink /unix", rc, 1);
    rc = v7_unlink("/etc");
    expect_denied("unlink /etc", rc, 1);
    rc = v7_unlink("/tmp/t1");
    expect_denied("unlink non-empty directory", rc, 17);
    rc = v7_unlink("/");
    expect_denied("unlink /", rc, 2);

    /* Mode and ownership of protected objects. */
    rc = v7_chmod("/etc", 0777);
    expect_denied("chmod /etc", rc, 1);
    rc = v7_chmod("/etc/passwd", 0777);
    expect_denied("chmod /etc/passwd", rc, 1);
    rc = v7_chmod("/tmp/t1", 0777);
    expect_ok("chmod /tmp/t1", rc);
    rc = v7_chown("/etc", 0, 0);
    expect_denied("chown /etc", rc, 1);

    /* Hard links must not alias protected objects. */
    rc = v7_link("/etc/passwd", "/tmp/pw_alias");
    expect_denied("link /etc/passwd", rc, 1);

    /* Dot entries corrupt the tree if removed. */
    if (v7_chdir("/tmp/t1") == 0) {
        rc = v7_unlink("..");
        expect_denied("unlink ..", rc, 1);
        rc = v7_unlink(".");
        expect_denied("unlink .", rc, 1);
    } else {
        fail("chdir /tmp/t1", -1, v7_errno);
    }

    /* An ordinary user must not be able to write the account database. */
    child = v7_fork();
    if (child == 0) {
        int fd;
        (void)v7_setuid(5);
        fd = v7_open("/etc/passwd", V7_O_WRONLY);
        if (fd < 0 && v7_errno == 13) {
            printf("PASS unprivileged write /etc/passwd\n");
            v7_exit(0);
        }
        printf("FAIL unprivileged write /etc/passwd fd=%d errno=%d\n", fd, v7_errno);
        v7_exit(1);
    }
    {
        int child_status = 0;
        (void)v7_wait(&child_status);
        if (((child_status >> 8) & 0xff) != 0) {
            failures++;
        }
    }

    /* Signals. */
    rc = v7_kill(1, 15);
    expect_denied("kill init", rc, 1);
    child = v7_fork();
    if (child == 0) {
        for (;;) {
        }
    }
    rc = v7_kill(child, 15);
    expect_ok("kill child", rc);
    (void)v7_wait(&status);
    child = v7_fork();
    if (child == 0) {
        v7_exit(0);
    }
    (void)v7_wait(&status);
    rc = v7_kill(child, 15);
    expect_denied("kill zombie", rc, 3);

    /* Priority changes. */
    child = v7_fork();
    if (child == 0) {
        for (;;) {
        }
    }
    rc = v7_setprio(child, 10);
    expect_ok("setprio child", rc);
    nice_value = proc_nice(child);
    if (nice_value == 10) {
        pass("setprio readback");
    } else {
        fail("setprio readback", nice_value, 0);
    }
    rc = v7_setprio(1, 10);
    expect_denied("setprio init", rc, 1);
    (void)v7_kill(child, 15);
    (void)v7_wait(&status);

    if (failures == 0) {
        printf("SECURITY TESTS PASSED\n");
        return 0;
    }
    printf("SECURITY TESTS FAILED %d\n", failures);
    return 1;
}
