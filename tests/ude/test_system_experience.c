/* ReUnix project code; not part of original Research Unix V7. */

#include <stdio.h>
#include <string.h>

#include "test_harness.h"
#include "ude/ude_clipboard.h"
#include "ude/ude_devices.h"
#include "ude/ude_monitor.h"
#include "ude/ude_platform.h"
#include "ude/ude_search.h"
#include "ude/ude_session.h"
#include "ude/ude_theme.h"
#include "ude/ude_wm.h"

void ude_test_system_experience(void)
{
    ude_window_manager wm;
    ude_session session;
    ude_device_registry devices;
    ude_search_state search;
    ude_recent_files recent;
    ude_display_layout layout;
    ude_wm_rule rule;
    ude_window *w;

    ude_wm_init(&wm, ude_rect_make(0, 28, 1280, 660), ude_theme_dark());

    /* #50: Window rules, sticky, workspace assignment, snapping/fullscreen */
    memset(&rule, 0, sizeof(rule));
    rule.in_use = true;
    rule.kind = -1;
    snprintf(rule.title_contains, sizeof(rule.title_contains), "Monitor");
    rule.workspace = 2;
    rule.always_on_top = true;
    UDE_CHECK(ude_wm_add_rule(&wm, &rule));

    w = ude_wm_create_window(&wm, "System Monitor", ude_rect_make(40, 40, 400, 300),
                             UDE_WINDOW_KIND_SYSTEM_INFORMATION);
    UDE_CHECK(w != NULL);
    UDE_CHECK_EQUAL_INT(2, w->workspace);
    UDE_CHECK(w->always_on_top);
    ude_wm_set_sticky(&wm, w, true);
    UDE_CHECK(w->sticky);
    UDE_CHECK(ude_wm_snap_window(&wm, w, UDE_WM_SNAP_LEFT));
    UDE_CHECK(ude_wm_toggle_fullscreen(&wm, w));
    UDE_CHECK(ude_wm_toggle_fullscreen(&wm, w));

    /* #43 & #44: Session save/restore & lock screen */
    ude_session_init(&session, "/tmp/reunix_test_session.conf");
    ude_session_capture(&session, &wm);
    UDE_CHECK_EQUAL_INT(1, session.count);
    UDE_CHECK(ude_session_save(&session));

    memset(&session, 0, sizeof(session));
    ude_session_init(&session, "/tmp/reunix_test_session.conf");
    UDE_CHECK(ude_session_load(&session));
    UDE_CHECK_EQUAL_INT(1, session.count);

    ude_test_reset_accounts();
    UDE_CHECK(ude_test_add_account("root", "root", 1));
    ude_session_lock(&session, "root");
    UDE_CHECK(ude_session_is_locked(&session));
    UDE_CHECK(!ude_session_unlock(&session, "wrong"));
    UDE_CHECK(ude_session_is_locked(&session));
    UDE_CHECK(ude_session_unlock(&session, "root"));
    UDE_CHECK(!ude_session_is_locked(&session));

    /* #45: Removable and mounted devices */
    ude_devices_init(&devices);
    UDE_CHECK(ude_devices_scan(&devices, "/tmp") >= 0);
    if (ude_devices_count(&devices) > 0) {
        UDE_CHECK(ude_devices_get(&devices, 0) != NULL);
    }

    /* #46: Global search */
    ude_search_init(&search);
    UDE_CHECK(ude_search_run(&search, "/tmp", "reunix_test_session", 2, 16) >= 0);

    /* #47: Recent files */
    ude_recent_init(&recent, "/tmp/reunix_test_recent.conf");
    ude_recent_clear(&recent);
    UDE_CHECK(ude_recent_add(&recent, "/etc/passwd"));
    UDE_CHECK(ude_recent_add(&recent, "/etc/reunix_tz"));
    UDE_CHECK_EQUAL_INT(2, ude_recent_count(&recent));
    UDE_CHECK(ude_recent_save(&recent));
    ude_recent_clear(&recent);
    UDE_CHECK_EQUAL_INT(0, ude_recent_count(&recent));
    UDE_CHECK(ude_recent_load(&recent));
    UDE_CHECK_EQUAL_INT(2, ude_recent_count(&recent));
    UDE_CHECK(ude_recent_get(&recent, 0) != NULL);

    /* #48: Clipboard history */
    ude_clipboard_history_clear();
    ude_clipboard_set("alpha");
    ude_clipboard_set("beta");
    UDE_CHECK(ude_clipboard_history_count() >= 2);
    UDE_CHECK(ude_clipboard_history_get(0) != NULL);
    UDE_CHECK(ude_clipboard_history_activate(1));
    UDE_CHECK(strcmp(ude_clipboard_get(), "alpha") == 0);
    ude_clipboard_history_clear();

    /* #49: Multi-monitor layout */
    ude_monitors_init(&layout, 1280, 720);
    {
        int m2 = ude_monitors_add(&layout, "DP-1", 1280, 0, 1280, 720, 60);
        UDE_CHECK(m2 == 1);
        UDE_CHECK(ude_monitors_arrange_horizontal(&layout));
        UDE_CHECK(ude_monitors_set_primary(&layout, m2));
        UDE_CHECK_EQUAL_INT(m2, layout.primary);
        UDE_CHECK(ude_monitors_remove(&layout, m2));
    }

    ude_wm_clear_rules(&wm);
}
