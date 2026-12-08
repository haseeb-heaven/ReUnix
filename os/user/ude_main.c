/* ReUnix project code; not part of original Research Unix V7. */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <v7_sys.h>

#include "reunix/v7_devices.h"
#include "ude/ude_desktop.h"
#include "ude/ude_event.h"
#include "ude/ude_fb.h"
#include "ude/ude_fileman_window.h"
#include "ude/ude_platform.h"
#include "ude/ude_terminal_window.h"

#define BLIT_STRIP_ROWS 32
#define REUNIX_USER_DB_PATH "/etc/reunix_user"

void reunix_v7_set_active_user(const char *username);

static uint32_t *blit_strip_buffer = NULL;

static bool
load_saved_credentials(char *username, size_t user_cap, char *password, size_t pass_cap)
{
    int fd;
    char buf[96];
    int nread;
    char *colon;
    char *newline;

    fd = v7_open(REUNIX_USER_DB_PATH, V7_O_RDONLY);
    if (fd < 0) {
        return false;
    }
    nread = v7_read(fd, buf, sizeof(buf) - 1U);
    v7_close(fd);
    if (nread <= 0) {
        return false;
    }
    buf[nread] = '\0';
    newline = strchr(buf, '\n');
    if (newline != NULL) {
        *newline = '\0';
    }
    colon = strchr(buf, ':');
    if (colon == NULL || colon == buf || colon[1] == '\0') {
        return false;
    }
    *colon = '\0';
    snprintf(username, user_cap, "%s", buf);
    snprintf(password, pass_cap, "%s", colon + 1);
    return true;
}

static void
save_credentials(const char *username, const char *password)
{
    int fd;
    char buf[96];
    int len;

    fd = v7_creat(REUNIX_USER_DB_PATH, 0600);
    if (fd < 0) {
        return;
    }
    len = snprintf(buf, sizeof(buf), "%s:%s\n", username, password);
    if (len > 0) {
        v7_write(fd, buf, (size_t)len);
    }
    v7_close(fd);
}

static void
present_framebuffer(int fb_fd, const ude_framebuffer *framebuffer)
{
    int width = framebuffer->width;
    int height = framebuffer->height;

    if (blit_strip_buffer == NULL) {
        return;
    }

    for (int y0 = 0; y0 < height; y0 += BLIT_STRIP_ROWS) {
        int rows = height - y0;
        struct reunix_fb_blit blit;

        if (rows > BLIT_STRIP_ROWS) {
            rows = BLIT_STRIP_ROWS;
        }
        for (int row = 0; row < rows; row++) {
            const uint8_t *src =
                framebuffer->pixels + (size_t)(y0 + row) * (size_t)framebuffer->pitch;
            uint32_t *dst = blit_strip_buffer + (size_t)row * (size_t)width;
            for (int x = 0; x < width; x++) {
                uint32_t red = src[x * 3 + 0];
                uint32_t green = src[x * 3 + 1];
                uint32_t blue = src[x * 3 + 2];
                dst[x] = (red << 16) | (green << 8) | blue;
            }
        }

        blit.x = 0;
        blit.y = y0;
        blit.width = (uint32_t)width;
        blit.height = (uint32_t)rows;
        blit.src_stride_pixels = (uint32_t)width;
        blit.pixels = blit_strip_buffer;
        v7_ioctl(fb_fd, REUNIX_FB_IOCTL_BLIT_RECT, &blit);
    }
}

static int
translate_scancode(const struct reunix_kbd_event *kbd)
{
    switch (kbd->scancode) {
    case 0x48:
        return UDE_KEY_UP;
    case 0x50:
        return UDE_KEY_DOWN;
    case 0x4b:
        return UDE_KEY_LEFT;
    case 0x4d:
        return UDE_KEY_RIGHT;
    case 0x47:
        return UDE_KEY_HOME;
    case 0x4f:
        return UDE_KEY_END;
    case 0x53:
        return UDE_KEY_DELETE;
    case 0x0e:
        return UDE_KEY_BACKSPACE;
    case 0x1c:
        return UDE_KEY_ENTER;
    case 0x01:
        return UDE_KEY_ESCAPE;
    case 0x0f:
        return UDE_KEY_TAB;
    default:
        return (int)(unsigned char)kbd->ascii;
    }
}

static uint32_t
translate_modifiers(uint8_t raw_modifiers)
{
    uint32_t result = 0;
    if ((raw_modifiers & REUNIX_KBD_MOD_SHIFT) != 0) {
        result |= UDE_MODIFIER_SHIFT;
    }
    if ((raw_modifiers & REUNIX_KBD_MOD_CTRL) != 0) {
        result |= UDE_MODIFIER_CONTROL;
    }
    return result;
}

int
main(int argc, char **argv, char **envp)
{
    int fb_fd;
    int mouse_fd;
    int kbd_fd;
    struct reunix_fb_info fb_info;
    ude_framebuffer framebuffer;
    ude_desktop desktop;
    char saved_username[32];
    char saved_password[32];
    bool has_saved_user;
    bool session_launched = false;
    int pointer_x;
    int pointer_y;
    uint8_t prev_buttons = 0;
    uint32_t tick_count = 0;

    (void)argc;
    (void)argv;
    (void)envp;

    fb_fd = v7_open("/dev/fb0", V7_O_RDWR);
    if (fb_fd < 0) {
        fprintf(stderr, "ude: unable to open /dev/fb0\n");
        return 1;
    }
    memset(&fb_info, 0, sizeof(fb_info));
    if (v7_ioctl(fb_fd, REUNIX_FB_IOCTL_GET_INFO, &fb_info) < 0 ||
        fb_info.width == 0 || fb_info.height == 0) {
        fprintf(stderr, "ude: REUNIX_FB_IOCTL_GET_INFO failed\n");
        v7_close(fb_fd);
        return 1;
    }

    mouse_fd = v7_open("/dev/mouse", V7_O_RDONLY);
    kbd_fd = v7_open("/dev/kbd", V7_O_RDONLY);

    blit_strip_buffer = (uint32_t *)malloc((size_t)fb_info.width * BLIT_STRIP_ROWS *
                                           sizeof(uint32_t));
    if (blit_strip_buffer == NULL) {
        fprintf(stderr, "ude: out of memory allocating blit buffer\n");
        if (kbd_fd >= 0) {
            v7_close(kbd_fd);
        }
        if (mouse_fd >= 0) {
            v7_close(mouse_fd);
        }
        v7_close(fb_fd);
        return 1;
    }

    if (!ude_fb_create(&framebuffer, (int)fb_info.width, (int)fb_info.height,
                       UDE_PIXEL_FORMAT_RGB888)) {
        fprintf(stderr, "ude: unable to create framebuffer\n");
        free(blit_strip_buffer);
        if (kbd_fd >= 0) {
            v7_close(kbd_fd);
        }
        if (mouse_fd >= 0) {
            v7_close(mouse_fd);
        }
        v7_close(fb_fd);
        return 1;
    }

    ude_desktop_init(&desktop, &framebuffer, "/");
    saved_username[0] = '\0';
    saved_password[0] = '\0';
    has_saved_user = load_saved_credentials(saved_username, sizeof(saved_username),
                                            saved_password, sizeof(saved_password));
    ude_desktop_begin_login(&desktop, !has_saved_user, saved_username, saved_password);

    pointer_x = (int)fb_info.width / 2;
    pointer_y = (int)fb_info.height / 2;
    desktop.pointer_x = pointer_x;
    desktop.pointer_y = pointer_y;

    ude_desktop_tick(&desktop);
    ude_desktop_render(&desktop);
    present_framebuffer(fb_fd, &framebuffer);

    fprintf(stderr, "REUNIX_UDE_READY %ux%ux%u\n",
            fb_info.width, fb_info.height, fb_info.bpp);

    while (!desktop.exit_requested) {
        bool need_present = false;
        struct reunix_mouse_event mouse_evt;
        struct reunix_kbd_event kbd_evt;

        while (mouse_fd >= 0 &&
               v7_read(mouse_fd, &mouse_evt, sizeof(mouse_evt)) == (int)sizeof(mouse_evt)) {
            int next_x = pointer_x + (int)mouse_evt.delta_x;
            int next_y = pointer_y + (int)mouse_evt.delta_y;

            if (next_x < 0) {
                next_x = 0;
            } else if (next_x >= (int)fb_info.width) {
                next_x = (int)fb_info.width - 1;
            }
            if (next_y < 0) {
                next_y = 0;
            } else if (next_y >= (int)fb_info.height) {
                next_y = (int)fb_info.height - 1;
            }

            if (next_x != pointer_x || next_y != pointer_y) {
                ude_event ev = ude_event_make_mouse(UDE_EVENT_MOUSE_MOVE, next_x, next_y,
                                                    mouse_evt.buttons);
                pointer_x = next_x;
                pointer_y = next_y;
                ude_desktop_handle_event(&desktop, &ev);
                need_present = true;
            }

            if ((mouse_evt.buttons & 0x01U) != (prev_buttons & 0x01U)) {
                ude_event_type type = (mouse_evt.buttons & 0x01U) != 0
                                          ? UDE_EVENT_MOUSE_DOWN
                                          : UDE_EVENT_MOUSE_UP;
                ude_event ev = ude_event_make_mouse(type, pointer_x, pointer_y,
                                                    UDE_MOUSE_BUTTON_LEFT);
                ude_desktop_handle_event(&desktop, &ev);
                need_present = true;
            }
            if ((mouse_evt.buttons & 0x02U) != (prev_buttons & 0x02U)) {
                ude_event_type type = (mouse_evt.buttons & 0x02U) != 0
                                          ? UDE_EVENT_MOUSE_DOWN
                                          : UDE_EVENT_MOUSE_UP;
                ude_event ev = ude_event_make_mouse(type, pointer_x, pointer_y,
                                                    UDE_MOUSE_BUTTON_RIGHT);
                ude_desktop_handle_event(&desktop, &ev);
                need_present = true;
            }
            prev_buttons = mouse_evt.buttons;
        }

        while (kbd_fd >= 0 &&
               v7_read(kbd_fd, &kbd_evt, sizeof(kbd_evt)) == (int)sizeof(kbd_evt)) {
            uint32_t mods = translate_modifiers(kbd_evt.modifiers);
            int keycode = translate_scancode(&kbd_evt);

            if (kbd_evt.pressed && (mods & UDE_MODIFIER_CONTROL) != 0 &&
                (kbd_evt.ascii == 'q' || kbd_evt.ascii == 'Q' || kbd_evt.ascii == 0x11)) {
                desktop.exit_requested = true;
                break;
            }

            if (kbd_evt.pressed && (keycode != 0 || kbd_evt.ascii != 0)) {
                ude_event ev = ude_event_make_key(UDE_EVENT_KEY_DOWN, keycode,
                                                  (char)kbd_evt.ascii, mods);
                ude_desktop_handle_event(&desktop, &ev);
                need_present = true;
            }
        }

        ude_desktop_tick(&desktop);

        if (!desktop.login_active && !session_launched) {
            if (desktop.credentials_changed) {
                save_credentials(desktop.saved_username, desktop.saved_password);
                desktop.credentials_changed = false;
            }
            reunix_v7_set_active_user(desktop.active_username);
            ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_LAUNCH_FILE_MANAGER);
            ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_LAUNCH_TERMINAL);
            session_launched = true;
            need_present = true;
        }

        tick_count++;
        if (need_present || (tick_count % 12U) == 0U) {
            ude_desktop_render(&desktop);
            present_framebuffer(fb_fd, &framebuffer);
        }

        if (!need_present) {
            ude_platform_sleep_milliseconds(4);
        }
    }

    ude_terminal_window_reset();
    ude_fileman_window_reset();
    ude_fb_destroy(&framebuffer);
    free(blit_strip_buffer);
    blit_strip_buffer = NULL;

    if (kbd_fd >= 0) {
        v7_close(kbd_fd);
    }
    if (mouse_fd >= 0) {
        v7_close(mouse_fd);
    }
    v7_close(fb_fd);
    return 0;
}
