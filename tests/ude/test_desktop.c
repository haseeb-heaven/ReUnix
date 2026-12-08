/* ReUnix project code; not part of original Research Unix V7. */

#include <stdio.h>
#include <string.h>

#include "test_harness.h"
#include "ude/ude_desktop.h"
#include "ude/ude_fb.h"
#include "ude/ude_fileman_window.h"
#include "ude/ude_platform.h"
#include "ude/ude_terminal_window.h"

#ifndef UDE_TEST_OUTPUT_DIR
#define UDE_TEST_OUTPUT_DIR "."
#endif

void
ude_test_desktop(void)
{
    ude_framebuffer framebuffer;
    ude_desktop desktop;
    char screenshot_path[512];
    ude_event event;
    uint32_t dark_checksum;
    uint32_t light_checksum;

    UDE_CHECK(ude_fb_create(&framebuffer, 1024, 768, UDE_PIXEL_FORMAT_RGB888));
    ude_desktop_init(&desktop, &framebuffer, ".");

    /* Launch Terminal, File Manager, System Info, and Settings via desktop actions. */
    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_LAUNCH_TERMINAL));
    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_LAUNCH_FILE_MANAGER));
    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_OPEN_SYSTEM_INFO));
    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_OPEN_SETTINGS));
    UDE_CHECK_EQUAL_INT(4, ude_wm_visible_window_count(&desktop.window_manager));

    /* Open top-left Applications menu via pointer click and render. */
    event = ude_event_make_mouse(UDE_EVENT_MOUSE_DOWN, 24, 12, UDE_MOUSE_BUTTON_LEFT);
    UDE_CHECK(ude_desktop_handle_event(&desktop, &event));
    UDE_CHECK_EQUAL_INT(0, desktop.open_menu_index);

    ude_desktop_tick(&desktop);
    ude_desktop_render(&desktop);
    dark_checksum = ude_fb_checksum(&framebuffer);

    snprintf(screenshot_path, sizeof(screenshot_path), "%s/ude_desktop_shell.ppm",
             UDE_TEST_OUTPUT_DIR);
    UDE_CHECK(ude_fb_write_ppm(&framebuffer, screenshot_path));

    /* Toggle theme and verify framebuffer updates cleanly. */
    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_TOGGLE_THEME));
    ude_desktop_render(&desktop);
    light_checksum = ude_fb_checksum(&framebuffer);
    UDE_CHECK(dark_checksum != light_checksum);

    /* Verify startup create-account + sign-in login workflow. */
    ude_desktop_begin_login(&desktop, true, "", "");
    UDE_CHECK(desktop.login_active);
    UDE_CHECK(desktop.login_create_mode);
    {
        const char *user = "dmr";
        const char *pass = "v7";
        for (int i = 0; user[i] != '\0'; i++) {
            event = ude_event_make_key(UDE_EVENT_KEY_DOWN, user[i], user[i], 0);
            UDE_CHECK(ude_desktop_handle_event(&desktop, &event));
        }
        event = ude_event_make_key(UDE_EVENT_KEY_DOWN, UDE_KEY_TAB, '\t', 0);
        UDE_CHECK(ude_desktop_handle_event(&desktop, &event));
        for (int i = 0; pass[i] != '\0'; i++) {
            event = ude_event_make_key(UDE_EVENT_KEY_DOWN, pass[i], pass[i], 0);
            UDE_CHECK(ude_desktop_handle_event(&desktop, &event));
        }
        event = ude_event_make_key(UDE_EVENT_KEY_DOWN, UDE_KEY_ENTER, '\r', 0);
        UDE_CHECK(ude_desktop_handle_event(&desktop, &event));
    }
    UDE_CHECK(!desktop.login_active);
    UDE_CHECK(desktop.credentials_changed);
    UDE_CHECK(strcmp(desktop.active_username, "dmr") == 0);

    /* Exit action sets exit_requested flag. */
    UDE_CHECK(!desktop.exit_requested);
    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_EXIT));
    UDE_CHECK(desktop.exit_requested);

    ude_terminal_window_reset();
    ude_fileman_window_reset();
    ude_fb_destroy(&framebuffer);
}
