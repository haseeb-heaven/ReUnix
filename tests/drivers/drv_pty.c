/* ReUnix project code; not part of original Research Unix V7.
 * Guest test for the PTY driver (/dev/ptym0, /dev/ptys0, char major 11):
 * window-size ioctl roundtrip, pointer validation, bidirectional data flow,
 * EOF on peer close, and error returns for invalid ioctls. */

#include "v7_sys.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define V7_EIO 5
#define V7_EFAULT 14
#define V7_ENOTTY 25

static int failures = 0;

static void check(int cond, const char *what)
{
    if (cond) {
        printf("ok   %s\n", what);
    } else {
        printf("FAIL %s\n", what);
        failures++;
    }
}

int main(void)
{
    struct v7_winsize ws_set;
    struct v7_winsize ws_get;
    char buf[32];
    int master;
    int slave;
    int n;
    int rc;

    master = v7_open("/dev/ptym0", V7_O_RDWR);
    slave = v7_open("/dev/ptys0", V7_O_RDWR);
    printf("PTY open master=%d slave=%d\n", master, slave);
    if (master < 0 || slave < 0) {
        printf("FAIL open pty devices errno=%d\n", v7_errno);
        printf("REUNIX_DRV_PTY_FAIL\n");
        return 1;
    }

    ws_set.ws_row = 40;
    ws_set.ws_col = 120;
    ws_set.ws_xpixel = 960;
    ws_set.ws_ypixel = 480;
    rc = v7_ioctl(master, V7_TIOCSWINSZ, &ws_set);
    check(rc == 0, "TIOCSWINSZ accepted");
    memset(&ws_get, 0, sizeof(ws_get));
    rc = v7_ioctl(master, V7_TIOCGWINSZ, &ws_get);
    printf("PTY winsize rc=%d rows=%u cols=%u\n", rc, ws_get.ws_row, ws_get.ws_col);
    check(rc == 0 && ws_get.ws_row == 40 && ws_get.ws_col == 120,
          "TIOCGWINSZ roundtrip 40x120");

    v7_errno = 0;
    rc = v7_ioctl(master, V7_TIOCGWINSZ, (void *)0x3ffffff0UL);
    printf("PTY badptr_out rc=%d errno=%d\n", rc, v7_errno);
    check(rc < 0 && v7_errno == V7_EFAULT, "TIOCGWINSZ rejects out-of-range pointer");

    v7_errno = 0;
    rc = v7_ioctl(master, V7_TIOCSWINSZ, (void *)0x3ffffff0UL);
    printf("PTY badptr_in rc=%d errno=%d\n", rc, v7_errno);
    check(rc < 0 && v7_errno == V7_EFAULT, "TIOCSWINSZ rejects out-of-range pointer");

    v7_errno = 0;
    rc = v7_ioctl(master, 0x1234, (void *)0);
    printf("PTY unknown_ioctl rc=%d errno=%d\n", rc, v7_errno);
    check(rc < 0 && v7_errno == V7_ENOTTY, "unknown ioctl returns ENOTTY");

    memset(buf, 0, sizeof(buf));
    n = (int)v7_write(master, "hello", 5);
    check(n == 5, "write 5 bytes to master");
    memset(buf, 0, sizeof(buf));
    n = (int)v7_read(slave, buf, 5);
    printf("PTY m2s n=%d data=%.5s\n", n, buf);
    check(n == 5 && memcmp(buf, "hello", 5) == 0, "master to slave data flow");

    memset(buf, 0, sizeof(buf));
    n = (int)v7_write(slave, "world", 5);
    check(n == 5, "write 5 bytes to slave");
    memset(buf, 0, sizeof(buf));
    n = (int)v7_read(master, buf, 5);
    printf("PTY s2m n=%d data=%.5s\n", n, buf);
    check(n == 5 && memcmp(buf, "world", 5) == 0, "slave to master data flow");

    v7_close(master);
    memset(buf, 0, sizeof(buf));
    n = (int)v7_read(slave, buf, 4);
    printf("PTY eof n=%d\n", n);
    check(n == 0, "slave read returns EOF after master closes");

    v7_close(slave);

    /* A master writing with no slave open must fail with EIO, not sleep
     * forever when the 1 KiB buffer fills. */
    {
        char big[2048];
        int m2;
        int wr;

        m2 = v7_open("/dev/ptym1", V7_O_RDWR);
        check(m2 >= 0, "open /dev/ptym1 without slave");
        if (m2 >= 0) {
            memset(big, 'x', sizeof(big));
            v7_errno = 0;
            wr = (int)v7_write(m2, big, sizeof(big));
            printf("PTY master_no_slave write=%d errno=%d\n", wr, v7_errno);
            check(wr < 0 && v7_errno == V7_EIO,
                  "master write with no slave returns EIO");
            v7_close(m2);
        }
    }

    if (failures == 0) {
        printf("REUNIX_DRV_PTY_OK\n");
        return 0;
    }
    printf("REUNIX_DRV_PTY_FAIL failures=%d\n", failures);
    return 1;
}
