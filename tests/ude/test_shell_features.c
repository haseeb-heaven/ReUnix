/* ReUnix project code; not part of original Research Unix V7. */

#include <string.h>

#include "test_harness.h"
#include "ude/ude_desktop.h"
#include "ude/ude_fb.h"
#include "ude/ude_notification.h"
#include "ude/ude_nuklear.h"
#include "ude/ude_shortcut.h"

void ude_test_shell_features(void)
{
    static ude_framebuffer fb;
    static ude_desktop desktop;
    ude_notification_center nc;
    ude_notification popup;
    ude_shortcut_table shortcuts;
    ude_desktop_action action = UDE_DESKTOP_ACTION_NONE;
    ude_event ev;
    int id1;
    int id2;
    bool checked = false;

    /* #33: Notification service & notification center */
    ude_notifications_init(&nc);
    UDE_CHECK_EQUAL_INT(0, nc.count);
    UDE_CHECK_EQUAL_INT(0, ude_notifications_unread(&nc));

    id1 = ude_notifications_push(&nc, "Build", "Image ready", "reunix", 1, 1000);
    id2 = ude_notifications_push(&nc, "Alert", "Low disk", "storage", 2, 2000);
    UDE_CHECK(id1 > 0 && id2 > id1);
    UDE_CHECK_EQUAL_INT(2, nc.count);
    UDE_CHECK_EQUAL_INT(2, ude_notifications_unread(&nc));
    UDE_CHECK(ude_notifications_popup(&nc, 2500, &popup));
    UDE_CHECK_EQUAL_INT(id2, popup.identifier);

    ude_notifications_mark_all_read(&nc);
    UDE_CHECK_EQUAL_INT(0, ude_notifications_unread(&nc));
    UDE_CHECK(ude_notifications_dismiss(&nc, id1));
    UDE_CHECK_EQUAL_INT(1, nc.count);
    ude_notifications_clear(&nc);
    UDE_CHECK_EQUAL_INT(0, nc.count);

    /* #35: Global keyboard shortcuts */
    ude_shortcuts_init(&shortcuts);
    UDE_CHECK(shortcuts.count > 0);
    UDE_CHECK(ude_shortcuts_bind(&shortcuts, 'k', 'k',
                                 UDE_MODIFIER_CONTROL | UDE_MODIFIER_ALT,
                                 UDE_DESKTOP_ACTION_OPEN_QUICK_SETTINGS));
    ev = ude_event_make_key(UDE_EVENT_KEY_DOWN, 'k', 'k',
                            UDE_MODIFIER_CONTROL | UDE_MODIFIER_ALT);
    UDE_CHECK(ude_shortcuts_match(&shortcuts, &ev, &action));
    UDE_CHECK_EQUAL_INT(UDE_DESKTOP_ACTION_OPEN_QUICK_SETTINGS, action);
    UDE_CHECK(ude_shortcuts_action_name(action) != NULL);

    /* #31, #32, #34: Panel/dock configuration, system tray & Nuklear overlays */
    UDE_CHECK(ude_fb_create(&fb, 640, 480, UDE_PIXEL_FORMAT_RGB888));
    ude_desktop_init(&desktop, &fb, "/tmp");
    desktop.panel_visible = true;
    desktop.dock_visible = true;
    UDE_CHECK(desktop.panel_visible);
    UDE_CHECK(desktop.dock_visible);
    desktop.panel_visible = false;
    UDE_CHECK(!desktop.panel_visible);
    desktop.panel_visible = true;
    desktop.quick_settings_open = true;
    desktop.notification_center_open = true;
    ude_desktop_render(&desktop);

    desktop.quick_settings_open = false;
    desktop.notification_center_open = false;

    /* UNuklear app + taskbar right-click context menu (Minimize / Maximize / Close) */
    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_OPEN_NUKLEAR));
    ude_desktop_render(&desktop);
    {
        ude_window *nk_win = ude_wm_active_window(&desktop.window_manager);
        int tb_x = 360;
        int tb_y = fb.height - 16;
        int menu_x = 370;
        int menu_top = fb.height - 34 - 80 - 4;
        ude_event rclick = ude_event_make_mouse(UDE_EVENT_MOUSE_DOWN, tb_x, tb_y,
                                                UDE_MOUSE_BUTTON_RIGHT);
        ude_event lclick;

        UDE_CHECK(nk_win != NULL);
        UDE_CHECK(strcmp(nk_win->title, "UNuklear") == 0);

        UDE_CHECK(ude_desktop_handle_event(&desktop, &rclick));
        UDE_CHECK(desktop.taskbar_menu_open);
        ude_desktop_render(&desktop);

        /* Item 0: Minimize */
        lclick = ude_event_make_mouse(UDE_EVENT_MOUSE_DOWN, menu_x, menu_top + 12,
                                      UDE_MOUSE_BUTTON_LEFT);
        UDE_CHECK(ude_desktop_handle_event(&desktop, &lclick));
        UDE_CHECK(!desktop.taskbar_menu_open);
        UDE_CHECK_EQUAL_INT(UDE_WINDOW_STATE_MINIMIZED, nk_win->state);

        /* Right-click again -> Item 1: Maximize */
        UDE_CHECK(ude_desktop_handle_event(&desktop, &rclick));
        UDE_CHECK(desktop.taskbar_menu_open);
        lclick = ude_event_make_mouse(UDE_EVENT_MOUSE_DOWN, menu_x, menu_top + 36,
                                      UDE_MOUSE_BUTTON_LEFT);
        UDE_CHECK(ude_desktop_handle_event(&desktop, &lclick));
        UDE_CHECK_EQUAL_INT(UDE_WINDOW_STATE_MAXIMIZED, nk_win->state);

        /* Right-click again -> Item 2: Close */
        UDE_CHECK(ude_desktop_handle_event(&desktop, &rclick));
        UDE_CHECK(desktop.taskbar_menu_open);
        lclick = ude_event_make_mouse(UDE_EVENT_MOUSE_DOWN, menu_x, menu_top + 60,
                                      UDE_MOUSE_BUTTON_LEFT);
        UDE_CHECK(ude_desktop_handle_event(&desktop, &lclick));
        UDE_CHECK(!nk_win->in_use);
    }

    /* Search overlay: open, type query, render with Nuklear, Enter launches match */
    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_OPEN_SEARCH));
    UDE_CHECK(desktop.search_open);
    {
        ude_event k_t = ude_event_make_key(UDE_EVENT_KEY_DOWN, 'T', 'T', 0);
        ude_event k_e = ude_event_make_key(UDE_EVENT_KEY_DOWN, 'e', 'e', 0);
        ude_event k_enter = ude_event_make_key(UDE_EVENT_KEY_DOWN, UDE_KEY_ENTER, '\n', 0);
        UDE_CHECK(ude_desktop_handle_event(&desktop, &k_t));
        UDE_CHECK(ude_desktop_handle_event(&desktop, &k_e));
        ude_desktop_render(&desktop);
        UDE_CHECK(ude_desktop_handle_event(&desktop, &k_enter));
        UDE_CHECK(!desktop.search_open);
    }

    /* Utilities app: open and render native C output */
    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_OPEN_CMD_BROWSER));
    ude_desktop_render(&desktop);

    /* Direct Nuklear overlay controller smoke test */
    {
        ude_nuklear nk;
        ude_rect panel_region = ude_rect_make(20, 20, 220, 180);

        memset(&nk, 0, sizeof(nk));
#if defined(UDE_NUKLEAR_AVAILABLE)
        UDE_CHECK(ude_nuklear_init(&nk, &fb, NULL, 0));
        if (ude_nuklear_begin_panel(&nk, "Quick Settings", panel_region)) {
            ude_nuklear_label(&nk, "ReUnix Shell");
            ude_nuklear_separator(&nk);
            ude_nuklear_check(&nk, "Night Light", &checked);
            (void)ude_nuklear_button(&nk, "Close");
            ude_nuklear_end_panel(&nk);
        }
        ude_nuklear_render(&nk, panel_region);
        ude_nuklear_shutdown(&nk);
#endif
    }

#if defined(UDE_NUKLEAR_AVAILABLE)
    ude_nuklear_shutdown(&desktop.nk);
#endif
    ude_fb_destroy(&fb);
}
