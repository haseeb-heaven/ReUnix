/* ReUnix project code; not part of original Research Unix V7.
 * Guest test for console separation: /dev/console is the VGA text console
 * (char major 0, writes to 0xb8000) and /dev/sr0 is the 8250 serial tty.
 * The VGA marker is read back from physical memory through /dev/mem. */

#include "v7_sys.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define VGA_TEXT_PHYS 0xb8000UL
#define VGA_TEXT_BYTES 4000

static const char vga_marker[] = "VGA_CONSOLE_MARK_7Q";
static const char serial_marker[] = "SERIAL_CONSOLE_MARK_7Q\n";

static int contains_even(const unsigned char *buf, int len, const char *needle)
{
    int nlen = (int)strlen(needle);
    int i;
    int j;

    for (i = 0; i + nlen * 2 <= len; i += 2) {
        for (j = 0; j < nlen; j++) {
            if (buf[i + j * 2] != (unsigned char)needle[j]) {
                break;
            }
        }
        if (j == nlen) {
            return 1;
        }
    }
    return 0;
}

int main(void)
{
    unsigned char screen[VGA_TEXT_BYTES];
    int fd;
    int n;
    int found_vga = 0;

    fd = v7_open("/dev/console", V7_O_WRONLY);
    printf("CONSOLE open_fd=%d\n", fd);
    if (fd >= 0) {
        n = (int)v7_write(fd, vga_marker, strlen(vga_marker));
        printf("CONSOLE vga_write=%d\n", n);
        v7_close(fd);
    }

    fd = v7_open("/dev/sr0", V7_O_WRONLY);
    printf("SERIAL open_fd=%d\n", fd);
    if (fd >= 0) {
        n = (int)v7_write(fd, serial_marker, strlen(serial_marker));
        printf("SERIAL write=%d\n", n);
        v7_close(fd);
    }

    fd = v7_open("/dev/mem", V7_O_RDONLY);
    if (fd < 0) {
        printf("FAIL open /dev/mem errno=%d\n", v7_errno);
        printf("REUNIX_DRV_CONSOLE_FAIL\n");
        return 1;
    }
    memset(screen, 0, sizeof(screen));
    v7_lseek(fd, (int32_t)VGA_TEXT_PHYS, 0);
    n = (int)v7_read(fd, screen, sizeof(screen));
    v7_close(fd);
    printf("VGA_TEXT read=%d\n", n);
    if (n == (int)sizeof(screen)) {
        found_vga = contains_even(screen, n, vga_marker);
    }
    printf("VGA_MARKER found=%d\n", found_vga);
    if (found_vga) {
        printf("REUNIX_DRV_CONSOLE_OK\n");
        return 0;
    }
    printf("FAIL VGA marker not found in text buffer\n");
    printf("REUNIX_DRV_CONSOLE_FAIL\n");
    return 1;
}
