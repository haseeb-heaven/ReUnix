/* ReUnix project code; not part of original Research Unix V7. */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <v7_sys.h>

#include "mw/mw_inpututil.h"
#include "mw/mw_v7host.h"
#include "reunix/v7_devices.h"

typedef void (*v7fb_update_fn)(void *context, unsigned int *pixels, int stride_pixels, int x,
                               int y, int width, int height);

void v7fb_screen_set_update_callback(v7fb_update_fn callback, void *context);
void v7fb_screen_present_area(int x, int y, int width, int height);
void mw_debug_log(const char *text);

#include "device.h" /* SCREENDEVICE, PSD, GdHideCursor, GdShowCursor, GdMoveCursor */

/* Non-blocking input is injected straight into the Nano-X server that is
 * linked into this process (LINK_APP_INTO_SERVER=Y). */
extern void GsHandleMouseStatus(GR_COORD newx, GR_COORD newy, int newbuttons);
extern void GsDeliverKeyboardEvent(GR_WINDOW_ID wid, GR_EVENT_TYPE type, GR_KEY keyvalue,
                                  GR_KEYMOD modifiers, GR_SCANCODE scancode);

static int fb_fd = -1;
static int mouse_fd = -1;
static int kbd_fd = -1;
static struct reunix_fb_info fb_info;
static int surface_width;
static int surface_height;
static int surface_offset_x;
static int surface_offset_y;
static mw_mouse_state mouse_state;
static bool mouse_dirty;
static bool host_started;

static void present_rectangle(void *context, unsigned int *pixels, int stride_pixels, int x,
                              int y, int width, int height)
{
    static int presented;
    struct reunix_fb_blit blit;

    (void)context;
    if (fb_fd < 0 || pixels == NULL || width <= 0 || height <= 0)
        return;
    if (presented < 3) {
        char text[64];
        int len = snprintf(text, sizeof(text), "host: present %d %d %d %d\n", x, y, width,
                           height);
        if (len > 0)
            mw_debug_log(text);
        presented++;
    }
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

static GR_KEY translate_scancode(const struct reunix_kbd_event *event)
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
    case 0x49:
        return MWKEY_PAGEUP;
    case 0x4f:
        return MWKEY_END;
    case 0x51:
        return MWKEY_PAGEDOWN;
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
        return (GR_KEY)(unsigned char)event->ascii;
    }
}

static GR_KEYMOD translate_modifiers(unsigned char modifiers)
{
    GR_KEYMOD result = 0;

    if ((modifiers & REUNIX_KBD_MOD_SHIFT) != 0U)
        result |= MWKMOD_LSHIFT;
    if ((modifiers & REUNIX_KBD_MOD_CTRL) != 0U)
        result |= MWKMOD_LCTRL;
    if ((modifiers & REUNIX_KBD_MOD_ALT) != 0U)
        result |= MWKMOD_LALT;
    return result;
}

void mw_v7host_poll_input(void)
{
    struct reunix_mouse_event mouse_event;
    struct reunix_kbd_event kbd_event;

    while (mouse_fd >= 0 &&
           v7_read(mouse_fd, &mouse_event, sizeof(mouse_event)) == (int)sizeof(mouse_event)) {
        int buttons = 0;

        if ((mouse_event.buttons & 0x01U) != 0U)
            buttons |= MWBUTTON_L;
        if ((mouse_event.buttons & 0x02U) != 0U)
            buttons |= MWBUTTON_R;
        if ((mouse_event.buttons & 0x04U) != 0U)
            buttons |= MWBUTTON_M;
        if (mw_mouse_apply_delta(&mouse_state, mouse_event.delta_x, mouse_event.delta_y,
                                 buttons)) {
            mouse_dirty = true;
        }
        GsHandleMouseStatus((GR_COORD)mouse_state.x, (GR_COORD)mouse_state.y, buttons);
        if (mouse_event.wheel > 0) {
            GsHandleMouseStatus((GR_COORD)mouse_state.x, (GR_COORD)mouse_state.y,
                                buttons | MWBUTTON_SCROLLUP);
            GsHandleMouseStatus((GR_COORD)mouse_state.x, (GR_COORD)mouse_state.y, buttons);
        } else if (mouse_event.wheel < 0) {
            GsHandleMouseStatus((GR_COORD)mouse_state.x, (GR_COORD)mouse_state.y,
                                buttons | MWBUTTON_SCROLLDN);
            GsHandleMouseStatus((GR_COORD)mouse_state.x, (GR_COORD)mouse_state.y, buttons);
        }
    }

    while (kbd_fd >= 0 &&
           v7_read(kbd_fd, &kbd_event, sizeof(kbd_event)) == (int)sizeof(kbd_event)) {
        GR_KEY key = translate_scancode(&kbd_event);
        GR_KEYMOD modifiers = translate_modifiers(kbd_event.modifiers);

        if (key == 0 && kbd_event.ascii == 0)
            continue;
        GsDeliverKeyboardEvent(0,
                               kbd_event.pressed ? GR_EVENT_TYPE_KEY_DOWN
                                                 : GR_EVENT_TYPE_KEY_UP,
                               key, modifiers, (GR_SCANCODE)kbd_event.scancode);
    }
}

void mw_v7host_show_cursor(void)
{
    int guard;

    if (!host_started)
        return;
    /* MOUSE=NOMOUSE causes GdOpenMouse() to hide the cursor (curvisible < 0).
     * Advance curvisible until GdShowCursor() transitions 0 -> 1 and paints. */
    for (guard = 0; guard < 8; guard++) {
        int prev = GdShowCursor(&scrdev);
        if (prev >= 0) {
            if (prev > 0)
                GdHideCursor(&scrdev);
            break;
        }
    }
    GdMoveCursor((MWCOORD)mouse_state.x, (MWCOORD)mouse_state.y);
    mouse_dirty = true;
    mw_v7host_present_cursor();
}

void mw_v7host_present_cursor(void)
{
    mw_rect rects[2];
    int count;
    int i;

    if (!host_started)
        return;
    if (!mouse_dirty)
        return;
    mouse_dirty = false;
    GdHideCursor(&scrdev);
    GdMoveCursor((MWCOORD)mouse_state.x, (MWCOORD)mouse_state.y);
    GdShowCursor(&scrdev);
    count = mw_mouse_dirty_rects(&mouse_state, rects);
    for (i = 0; i < count; i++) {
        v7fb_screen_present_area(rects[i].x, rects[i].y, rects[i].width, rects[i].height);
    }
}

void mw_v7host_present_all(void)
{
    if (!host_started)
        return;
    v7fb_screen_present_area(0, 0, surface_width, surface_height);
}

bool mw_v7host_get_mem_info(struct reunix_mem_info *out)
{
    if (!host_started || fb_fd < 0 || out == NULL)
        return false;
    memset(out, 0, sizeof(*out));
    return v7_ioctl(fb_fd, REUNIX_FB_IOCTL_GET_MEM_INFO, out) >= 0;
}

static int32_t base_rtc_sec;
static int32_t last_rtc_sec;
static unsigned int sub_ms;

unsigned int mw_v7host_ticks_ms(void)
{
    int32_t now_sec = v7_time(NULL);

    if (base_rtc_sec == 0) {
        base_rtc_sec = now_sec;
        last_rtc_sec = now_sec;
        sub_ms = 0U;
    } else if (now_sec != last_rtc_sec) {
        last_rtc_sec = now_sec;
        sub_ms = 0U;
    }
    if (now_sec < base_rtc_sec)
        return sub_ms;
    return (unsigned int)(now_sec - base_rtc_sec) * 1000U + sub_ms;
}

void mw_v7host_advance_ticks(unsigned int delta_ms)
{
    int32_t now_sec = v7_time(NULL);

    (void)delta_ms;
    if (base_rtc_sec == 0) {
        base_rtc_sec = now_sec;
        last_rtc_sec = now_sec;
        sub_ms = 0U;
        return;
    }
    if (now_sec != last_rtc_sec) {
        last_rtc_sec = now_sec;
        sub_ms = 0U;
        return;
    }
    if (sub_ms < 950U)
        sub_ms++;
}

bool mw_v7host_start(void)
{
    if (host_started)
        return true;

    fb_fd = v7_open("/dev/fb0", V7_O_RDWR);
    if (fb_fd < 0) {
        mw_debug_log("host: fb open failed\n");
        return false;
    }
    memset(&fb_info, 0, sizeof(fb_info));
    if (v7_ioctl(fb_fd, REUNIX_FB_IOCTL_GET_INFO, &fb_info) < 0 || fb_info.width == 0U ||
        fb_info.height == 0U) {
        mw_debug_log("host: fb ioctl failed\n");
        v7_close(fb_fd);
        fb_fd = -1;
        return false;
    }
    mw_debug_log("host: fb ready\n");

    surface_width = SCREEN_WIDTH < (int)fb_info.width ? SCREEN_WIDTH : (int)fb_info.width;
    surface_height = SCREEN_HEIGHT < (int)fb_info.height ? SCREEN_HEIGHT : (int)fb_info.height;
    surface_offset_x = ((int)fb_info.width - surface_width) / 2;
    surface_offset_y = ((int)fb_info.height - surface_height) / 2;
    mw_mouse_init(&mouse_state, surface_width, surface_height);
    mouse_dirty = false;

    mouse_fd = v7_open("/dev/mouse", V7_O_RDONLY);
    kbd_fd = v7_open("/dev/kbd", V7_O_RDONLY);

    v7fb_screen_set_update_callback(present_rectangle, NULL);
    host_started = true;
    return true;
}
