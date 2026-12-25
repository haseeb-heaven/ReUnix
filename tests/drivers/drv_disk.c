/* ReUnix project code; not part of original Research Unix V7.
 * Guest test for the memory-disk (/dev/rmd0, char major 6) and ATA hard disk
 * (/dev/hd0, char major 4) drivers: successful reads/writes and EIO on
 * out-of-range block requests. */

#include "v7_sys.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define V7_EIO 5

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
    unsigned char pattern[512];
    unsigned char buffer[512];
    int fd;
    int n;
    int i;

    for (i = 0; i < 512; i++) {
        pattern[i] = (unsigned char)((i * 7) & 0xff);
    }
    memset(buffer, 0, sizeof(buffer));

    fd = v7_open("/dev/rmd0", V7_O_RDWR);
    check(fd >= 0, "open /dev/rmd0");
    if (fd >= 0) {
        n = (int)v7_write(fd, pattern, sizeof(pattern));
        printf("MDWRITE n=%d\n", n);
        check(n == 512, "write 512 bytes to /dev/rmd0");

        v7_lseek(fd, 0, 0);
        n = (int)v7_read(fd, buffer, sizeof(buffer));
        printf("MDREAD n=%d\n", n);
        check(n == 512, "read 512 bytes from /dev/rmd0");
        check(memcmp(pattern, buffer, sizeof(pattern)) == 0,
              "md0 write/read roundtrip matches");

        v7_errno = 0;
        v7_lseek(fd, 4096 * 512, 0);
        n = (int)v7_read(fd, buffer, sizeof(buffer));
        printf("MDOOR t n=%d errno=%d\n", n, v7_errno);
        check(n < 0 && v7_errno == V7_EIO, "md0 read past end returns EIO");
        v7_close(fd);
    }

    memset(buffer, 0, sizeof(buffer));
    fd = v7_open("/dev/hd0", V7_O_RDONLY);
    check(fd >= 0, "open /dev/hd0");
    if (fd >= 0) {
        n = (int)v7_read(fd, buffer, sizeof(buffer));
        printf("HDREAD n=%d first=%02x\n", n, buffer[0]);
        check(n == 512, "read 512 bytes from /dev/hd0");
        v7_close(fd);
    }

    memset(buffer, 0, sizeof(buffer));
    fd = v7_open("/dev/rhd0a", V7_O_RDONLY);
    check(fd >= 0, "open /dev/rhd0a");
    if (fd >= 0) {
        n = (int)v7_read(fd, buffer, sizeof(buffer));
        printf("HDAREAD n=%d first=%02x\n", n, buffer[0]);
        check(n == 512, "read 512 bytes from /dev/rhd0a");

        v7_errno = 0;
        v7_lseek(fd, 10000 * 512, 0);
        n = (int)v7_read(fd, buffer, sizeof(buffer));
        printf("HDA_OOR n=%d errno=%d\n", n, v7_errno);
        check(n < 0 && v7_errno == V7_EIO, "hd0a read past pseudo-partition returns EIO");
        v7_close(fd);
    }

    if (failures == 0) {
        printf("REUNIX_DRV_DISK_OK\n");
        return 0;
    }
    printf("REUNIX_DRV_DISK_FAIL failures=%d\n", failures);
    return 1;
}
