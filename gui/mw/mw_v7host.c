/* ReUnix project code; not part of original Research Unix V7. */

#include <windows.h>
#include <wintern.h>

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <v7_sys.h>

#include "mw/mw_v7host.h"
#include "reunix/v7_devices.h"

typedef void (*v7fb_update_fn)(void *context, unsigned int *pixels, int stride_pixels, int x,
                               int y, int width, int height);

void v7fb_screen_set_update_callback(v7fb_update_fn callback, void *context);

#define MW_HOST_TIMER_MS 34U

static int fb_fd = -1;
static int mouse_fd = -1;
static int kbd_fd = -1;
static struct reunix_fb_info fb_info;
static int surface_width;
static int surface_height;
static int surface_offset_x;
static int surface_offset_y;
static int pointer_x;
static int pointer_y;
static int pointer_buttons;
static bool host_started;

static int clamp_int(int value, int low, int high)
{
    if (value < low)
        return low;
    if (value > high)
        return high;
    return value;
}

static void present_rectangle(void *context, unsigned int *pixels, int stride_pixels, int x,
                              int y, int width, int height)
{
    struct reunix_fb_blit blit;

    (void)context;
    if (fb_fd < 0 || pixels == NULL || width <= 0 || height <= 0)
        return;
    if (x < 0) {
        width += x;
        x = 0;
    }
    if (y < 0) {
        height += y;
        y = 0;
    }
    if (x + width > surface_width)
        width = surface_width - x;
    if (y + height > surface_height)
        height = surface_height - y;
    if (width <= 0 || height <= 0)
        return;

    blit.x = x + surface_offset_x;
    blit.y = y + surface_offset_y;
    blit.width = (reunix_u32)width;
    blit.height = (reunix_u32)height;
    blit.src_stride_pixels = (reunix_u32)stride_pixels;
    blit.pixels = (const reunix_u32 *)(pixels + (size_t)y * (size_t)stride_pixels + (size_t)x);
    (void)v7_ioctl(fb_fd, REUNIX_FB_IOCTL_BLIT_RECT, &blit);
}

static MWKEY translate_scancode(const struct reunix_kbd_event *event)
{
    switch (event->scancode) {
    case 0x48:
        return MWKEY_UP;
    case 0x50:
        return MWKEY_DOWN;
    case 0x4b:
        return MWKEY_LEFT;
    case 0x4d:
        return MWKEY_RIGHT;
    case 0x47:
        return MWKEY_HOME;
    case 0x4f:
        return MWKEY_END;
    case 0x53:
        return MWKEY_DELETE;
    case 0x0e:
        return MWKEY_BACKSPACE;
    case 0x1c:
        return MWKEY_ENTER;
    case 0x01:
        return MWKEY_ESCAPE;
    case 0x0f:
        return MWKEY_TAB;
    default:
        return (MWKEY)(unsigned char)event->ascii;
    }
}

static MWKEYMOD translate_modifiers(unsigned char modifiers)
{
    MWKEYMOD result = 0;

    if ((modifiers & REUNIX_KBD_MOD_SHIFT) != 0U)
        result |= MWKMOD_LSHIFT;
    if ((modifiers & REUNIX_KBD_MOD_CTRL) != 0U)
        result |= MWKMOD_LCTRL;
    return result;
}

void mw_v7host_poll_input(void)
{
    struct reunix_mouse_event mouse_event;
    struct reunix_kbd_event kbd_event;

    while (mouse_fd >= 0 &&
           v7_read(mouse_fd, &mouse_event, sizeof(mouse_event)) == (int)sizeof(mouse_event)) {
        int buttons = (int)(mouse_event.buttons & 0x07U);
        int changed = buttons ^ pointer_buttons;
        int mw_buttons = 0;
        int mw_changed = 0;

        pointer_x = clamp_int(pointer_x + mouse_event.delta_x, 0, surface_width - 1);
        pointer_y = clamp_int(pointer_y + mouse_event.delta_y, 0, surface_height - 1);
        cursorx = (MWCOORD)pointer_x;
        cursory = (MWCOORD)pointer_y;
        MwCheckMouseWindow();

        if ((buttons & 0x01) != 0)
            mw_buttons |= MWBUTTON_L;
        if ((buttons & 0x02) != 0)
            mw_buttons |= MWBUTTON_R;
        if ((buttons & 0x04) != 0)
            mw_buttons |= MWBUTTON_M;
        if ((changed & 0x01) != 0)
            mw_changed |= MWBUTTON_L;
        if ((changed & 0x02) != 0)
            mw_changed |= MWBUTTON_R;
        if ((changed & 0x04) != 0)
            mw_changed |= MWBUTTON_M;
        pointer_buttons = buttons;
        MwDeliverMouseEvent(mw_buttons, mw_changed, 0);

        if (mouse_event.wheel > 0) {
            MwDeliverMouseEvent(MWBUTTON_SCROLLUP, MWBUTTON_SCROLLUP, 0);
        } else if (mouse_event.wheel < 0) {
            MwDeliverMouseEvent(MWBUTTON_SCROLLDN, MWBUTTON_SCROLLDN, 0);
        }
    }

    while (kbd_fd >= 0 &&
           v7_read(kbd_fd, &kbd_event, sizeof(kbd_event)) == (int)sizeof(kbd_event)) {
        MWKEY key = translate_scancode(&kbd_event);
        MWKEYMOD modifiers = translate_modifiers(kbd_event.modifiers);

        if (key == 0 && kbd_event.ascii == 0)
            continue;
        MwDeliverKeyboardEvent(key, modifiers, 0, kbd_event.pressed ? TRUE : FALSE);
    }
}

static void host_timer(HWND window, UINT message, UINT id, DWORD time)
{
    (void)window;
    (void)message;
    (void)id;
    (void)time;
    mw_v7host_poll_input();
}

bool mw_v7host_start(void)
{
    if (host_started)
        return true;

    fb_fd = v7_open("/dev/fb0", V7_O_RDWR);
    if (fb_fd < 0)
        return false;
    memset(&fb_info, 0, sizeof(fb_info));
    if (v7_ioctl(fb_fd, REUNIX_FB_IOCTL_GET_INFO, &fb_info) < 0 || fb_info.width == 0U ||
        fb_info.height == 0U) {
        v7_close(fb_fd);
        fb_fd = -1;
        return false;
    }

    surface_width = SCREEN_WIDTH < (int)fb_info.width ? SCREEN_WIDTH : (int)fb_info.width;
    surface_height = SCREEN_HEIGHT < (int)fb_info.height ? SCREEN_HEIGHT : (int)fb_info.height;
    surface_offset_x = ((int)fb_info.width - surface_width) / 2;
    surface_offset_y = ((int)fb_info.height - surface_height) / 2;
    pointer_x = surface_width / 2;
    pointer_y = surface_height / 2;
    pointer_buttons = 0;
    cursorx = (MWCOORD)pointer_x;
    cursory = (MWCOORD)pointer_y;

    mouse_fd = v7_open("/dev/mouse", V7_O_RDONLY);
    kbd_fd = v7_open("/dev/kbd", V7_O_RDONLY);

    v7fb_screen_set_update_callback(present_rectangle, NULL);
    (void)SetTimer(NULL, 0, MW_HOST_TIMER_MS, host_timer);
    host_started = true;
    return true;
}
