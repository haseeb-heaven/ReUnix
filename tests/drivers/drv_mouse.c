/* ReUnix project code; not part of original Research Unix V7.
 * Guest test for /dev/mouse (char major 9): PS/2 IntelliMouse packet decoding
 * (relative motion, buttons, wheel) driven by QMP input-send-event. */

#include "v7_sys.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "reunix/v7_devices.h"

int main(void)
{
    struct reunix_mouse_event events[16];
    int count = 0;
    int saw_move = 0;
    int saw_press = 0;
    int saw_release = 0;
    int saw_wheel = 0;
    int fd;
    int i;
    int32_t deadline;

    fd = v7_open("/dev/mouse", V7_O_RDONLY);
    if (fd < 0) {
        printf("FAIL open /dev/mouse errno=%d\n", v7_errno);
        printf("REUNIX_DRV_MOUSE_FAIL\n");
        return 1;
    }
    printf("MOUSE_READY\n");
    deadline = v7_time(0) + 25;
    while (count < 16 && v7_time(0) < deadline) {
        struct reunix_mouse_event ev;
        int n = v7_read(fd, &ev, sizeof(ev));
        if (n == (int)sizeof(ev)) {
            printf("MOUSE ev dx=%d dy=%d btn=%u wheel=%d\n",
                   ev.delta_x, ev.delta_y, ev.buttons, ev.wheel);
            events[count++] = ev;
            if (count >= 6) {
                break;
            }
        }
    }
    v7_close(fd);

    for (i = 0; i < count; i++) {
        if (events[i].delta_x == 40 && events[i].delta_y == 20 && events[i].buttons == 0U) {
            saw_move = 1;
        }
        if (events[i].buttons == 1U) {
            saw_press = 1;
        }
        if (saw_press && events[i].buttons == 0U) {
            saw_release = 1;
        }
        if (events[i].wheel != 0) {
            saw_wheel = 1;
        }
    }
    printf("MOUSE summary events=%d move=%d press=%d release=%d wheel=%d\n",
           count, saw_move, saw_press, saw_release, saw_wheel);

    if (!saw_move || !saw_press || !saw_release || !saw_wheel) {
        printf("FAIL missing expected mouse events\n");
        printf("REUNIX_DRV_MOUSE_FAIL\n");
        return 1;
    }

    printf("REUNIX_DRV_MOUSE_OK\n");
    return 0;
}
