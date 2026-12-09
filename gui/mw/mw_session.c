/* ReUnix project code; not part of original Research Unix V7.
 *
 * Microwindows session entry point.  Starts the V7 framebuffer/input host,
 * opens the built-in Nano-X server and runs the ReUnix desktop shell.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <v7_sys.h>

#include "mw/mw_auth.h"
#include "mw/mw_config.h"
#include "mw/mw_fs.h"
#include "mw/mw_ui.h"
#include "mw/mw_v7host.h"

#define EVENT_TIMEOUT_MS 30

static GR_WINDOW_ID event_window(GR_EVENT *event)
{
    switch (event->type) {
    case GR_EVENT_TYPE_EXPOSURE:
        return event->exposure.wid;
    case GR_EVENT_TYPE_BUTTON_DOWN:
    case GR_EVENT_TYPE_BUTTON_UP:
        return event->button.wid;
    case GR_EVENT_TYPE_MOUSE_MOTION:
        return event->mouse.wid;
    case GR_EVENT_TYPE_KEY_DOWN:
    case GR_EVENT_TYPE_KEY_UP:
        return event->keystroke.wid;
    case GR_EVENT_TYPE_CLOSE_REQ:
        return event->general.wid;
    default:
        return 0;
    }
}

static void run_ticks(void)
{
    int index;

    mw_desktop_tick();
    for (index = 0; index < mw_app_count(); index++) {
        mw_app *app = mw_app_at(index);

        if (app != NULL && app->open && app->tick != NULL)
            app->tick(app);
    }
}

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;

    mw_debug_log("session: start\n");
    if (!mw_v7host_start()) {
        mw_debug_log("session: host start failed\n");
        return 1;
    }
    mw_debug_log("session: host ready\n");

    {
        mw_passwd_entry ent;
        int uid = 1000;
        int gid = 1000;
        char user_cfg[128];

        if (mw_auth_find_user(MW_AUTH_PASSWD_PATH, "reunix", &ent)) {
            uid = ent.uid;
            gid = ent.gid;
            mw_auth_user_config_path(&ent, user_cfg, sizeof(user_cfg));
            if (ent.home[0] == '/')
                (void)mw_fs_chdir(ent.home);
        } else {
            (void)snprintf(user_cfg, sizeof(user_cfg), "/home/reunix/.ude.conf");
        }
        mw_config_set_active_path(user_cfg);

        if (v7_getuid() == 0) {
            if (v7_setgid(gid) < 0 || v7_setuid(uid) < 0)
                mw_debug_log("session: privilege drop failed\n");
            else
                mw_debug_log("session: dropped privileges to uid 1000\n");
        }
    }

    if (GrOpen() < 0) {
        mw_debug_log("session: GrOpen failed\n");
        return 1;
    }
    mw_debug_log("session: GrOpen ok\n");

    mw_ude_config cfg;

    mw_ui_init();
    mw_config_defaults(&cfg);
    if (mw_config_load_file(mw_config_active_path(), &cfg) ||
        mw_config_load_file(MW_CONFIG_PATH, &cfg)) {
        mw_config_apply(&cfg);
        mw_wm()->panel_pos = (cfg.panel_pos == 1) ? MW_PANEL_TOP : MW_PANEL_BOTTOM;
        mw_wm()->workspace_count = cfg.workspace_count;
        mw_wm()->snap_enabled = (cfg.snap_enabled != 0);
    }
    mw_terminal_register();
    mw_fileman_register();
    mw_editor_register();
    mw_archive_register();
    mw_calendar_register();
    mw_calc_register();
    mw_sysmon_register();
    mw_settings_register();
    mw_clock_register();
    mw_viewer_register();
    mw_paint_register();
    mw_screenshot_register();
    mw_sysinfo_register();
    mw_diskusage_register();
    mw_docview_register();
    mw_about_register();
    mw_desktop_set_wallpaper_path(cfg.wallpaper_path);
    mw_desktop_init();
    mw_v7host_present_all();
    mw_v7host_show_cursor();
    mw_debug_log("session: desktop ready\n");

    for (;;) {
        GR_EVENT event;

        mw_v7host_poll_input();
        GrGetNextEventTimeout(&event, EVENT_TIMEOUT_MS);
        mw_v7host_advance_ticks(event.type == GR_EVENT_TYPE_TIMEOUT ? EVENT_TIMEOUT_MS : 1U);
        mw_v7host_present_cursor();
        if (event.type != GR_EVENT_TYPE_TIMEOUT) {
            mw_app *app;

            if (event.type == GR_EVENT_TYPE_CLOSE_REQ) {
                app = mw_app_from_window(event.general.wid);
                if (app != NULL)
                    mw_app_close(app);
            } else if (!(event.type == GR_EVENT_TYPE_KEY_DOWN &&
                         mw_desktop_handle_global_key(&event))) {
                mw_desktop_event(&event);
                app = mw_app_from_window(event_window(&event));
                if (app != NULL && app->event != NULL)
                    app->event(app, &event);
                if (event.type == GR_EVENT_TYPE_BUTTON_DOWN)
                    mw_desktop_raise_panel();
            }
        }
        run_ticks();
    }
}
