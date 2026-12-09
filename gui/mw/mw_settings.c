/* ReUnix project code; not part of original Research Unix V7.
 *
 * USettings: UDE Desktop Settings application for selecting themes,
 * built-in wallpapers, scaling modes, and persisting preferences to
 * /etc/ude.conf across reboots.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "mw/mw_config.h"
#include "mw/mw_theme.h"
#include "mw/mw_ui.h"

#define SETTINGS_WIDTH 540
#define SETTINGS_HEIGHT 420

static mw_app settings_app;
static int settings_tab = 0; /* 0 = Appearance, 1 = Workspace & Input */
static int settings_dblclick_ms = 500;
static char settings_status[72] = "Changes apply live. Click Save to persist.";

static void settings_draw(mw_app *app)
{
    const mw_theme_palette *th = mw_theme_current();
    GR_WINDOW_ID wid = app->wid;
    char summary[72];
    int i;

    mw_fill_rect(wid, mw_gc, 0, 0, SETTINGS_WIDTH, SETTINGS_HEIGHT, th->window_bg);
    mw_fill_rect(wid, mw_gc, 0, 0, SETTINGS_WIDTH, 36, th->panel);
    mw_fill_rect(wid, mw_gc, 0, 35, SETTINGS_WIDTH, 2, th->accent);
    mw_draw_text(wid, mw_gc, 14, 10, "UDE Desktop Settings", th->panel_text);
    mw_draw_button(wid, mw_gc, 304, 6, 98, 24, "Appearance",
                   settings_tab == 0, settings_tab == 0);
    mw_draw_button(wid, mw_gc, 408, 6, 120, 24, "Workspace",
                   settings_tab == 1, settings_tab == 1);

    if (settings_tab == 0) {
        /* Theme Section */
        mw_draw_text(wid, mw_gc, 16, 50, "Desktop Theme:", th->window_text);
        for (i = 0; i < mw_theme_count(); i++) {
            int bx = 16 + i * 128;
            bool active = (mw_theme_index() == i);
            mw_draw_button(wid, mw_gc, bx, 74, 120, 30, mw_theme_name_at(i), active, active);
        }

        /* Wallpaper Section */
        mw_draw_text(wid, mw_gc, 16, 122, "Wallpaper Design:", th->window_text);
        for (i = 0; i < mw_wallpaper_count(); i++) {
            int col = i % 3;
            int row = i / 3;
            int bx = 16 + col * 172;
            int by = 146 + row * 38;
            bool active = (mw_wallpaper_index() == i);
            mw_draw_button(wid, mw_gc, bx, by, 162, 30, mw_wallpaper_name_at(i), active, active);
        }

        /* Scaling Mode Section */
        mw_draw_text(wid, mw_gc, 16, 236, "Wallpaper Scaling Mode:", th->window_text);
        for (i = 0; i < mw_scale_count(); i++) {
            int bx = 16 + i * 128;
            bool active = (mw_scale_index() == i);
            mw_draw_button(wid, mw_gc, bx, 260, 120, 30, mw_scale_name_at(i), active, active);
        }

        /* Preview / Active Summary Card */
        mw_fill_rect(wid, mw_gc, 16, 306, SETTINGS_WIDTH - 32, 42, th->card);
        mw_frame_rect(wid, mw_gc, 16, 306, SETTINGS_WIDTH - 32, 42, th->card_border);
        (void)snprintf(summary, sizeof(summary), "Active: %s  |  %s (%s)",
                       mw_theme_name(), mw_wallpaper_name(), mw_scale_name());
        mw_draw_text_limited(wid, mw_gc, 26, 319, summary, 60, th->panel_text);
    } else {
        const mw_wm_state *wm = mw_wm();
        static const int dbl_vals[3] = { 300, 500, 700 };
        static const char *const dbl_lbls[3] = { "300 ms", "500 ms", "700 ms" };

        mw_draw_text(wid, mw_gc, 16, 50, "Panel Position:", th->window_text);
        mw_draw_button(wid, mw_gc, 16, 74, 120, 30, "Bottom",
                       wm->panel_pos == MW_PANEL_BOTTOM, wm->panel_pos == MW_PANEL_BOTTOM);
        mw_draw_button(wid, mw_gc, 144, 74, 120, 30, "Top",
                       wm->panel_pos == MW_PANEL_TOP, wm->panel_pos == MW_PANEL_TOP);

        mw_draw_text(wid, mw_gc, 16, 122, "Virtual Desktops:", th->window_text);
        for (i = 0; i < 4; i++) {
            char nbuf[8];
            (void)snprintf(nbuf, sizeof(nbuf), "%d", i + 1);
            mw_draw_button(wid, mw_gc, 16 + i * 68, 146, 58, 30, nbuf,
                           wm->workspace_count == i + 1, wm->workspace_count == i + 1);
        }

        mw_draw_text(wid, mw_gc, 16, 194, "Double-Click Speed:", th->window_text);
        for (i = 0; i < 3; i++) {
            mw_draw_button(wid, mw_gc, 16 + i * 128, 218, 120, 30, dbl_lbls[i],
                           settings_dblclick_ms == dbl_vals[i],
                           settings_dblclick_ms == dbl_vals[i]);
        }

        mw_draw_text(wid, mw_gc, 16, 266, "Window Snapping & Tiling:", th->window_text);
        mw_draw_button(wid, mw_gc, 16, 290, 120, 30, "Enabled",
                       wm->snap_enabled, wm->snap_enabled);
        mw_draw_button(wid, mw_gc, 144, 290, 120, 30, "Disabled",
                       !wm->snap_enabled, !wm->snap_enabled);
    }

    /* Action Buttons */
    mw_draw_button(wid, mw_gc, 16, 360, 180, 30, "Save Preferences", false, true);
    mw_draw_button(wid, mw_gc, 208, 360, 140, 30, "Reset Defaults", false, false);

    mw_fill_rect(wid, mw_gc, 0, SETTINGS_HEIGHT - 22, SETTINGS_WIDTH, 22, th->panel_hi);
    mw_draw_text_limited(wid, mw_gc, 10, SETTINGS_HEIGHT - 19, settings_status, 64,
                         th->panel_text);
    GrFlush();
}

static void settings_event(mw_app *app, GR_EVENT *event)
{
    if (event->type == GR_EVENT_TYPE_EXPOSURE && event->exposure.wid == app->wid) {
        settings_draw(app);
    } else if (event->type == GR_EVENT_TYPE_BUTTON_DOWN && event->button.wid == app->wid) {
        int x = event->button.x;
        int y = event->button.y;
        int i;
        bool changed = false;

        GrSetFocus(app->wid);
        if (y >= 6 && y < 30) {
            if (x >= 304 && x < 402) {
                settings_tab = 0;
                settings_draw(app);
                return;
            } else if (x >= 408 && x < 528) {
                settings_tab = 1;
                settings_draw(app);
                return;
            }
        }
        if (y >= 360 && y < 390) {
            if (x >= 16 && x < 196) {
                const char *cfg_path = mw_config_active_path();
                mw_ude_config cfg;
                mw_config_defaults(&cfg);
                mw_config_capture(&cfg);
                cfg.panel_pos = (mw_wm()->panel_pos == MW_PANEL_TOP) ? 1 : 0;
                cfg.workspace_count = mw_wm()->workspace_count;
                cfg.double_click_ms = settings_dblclick_ms;
                cfg.snap_enabled = mw_wm()->snap_enabled ? 1 : 0;
                (void)snprintf(cfg.wallpaper_path, sizeof(cfg.wallpaper_path), "%s",
                               mw_desktop_wallpaper_path());
                if (mw_config_save_file(cfg_path, &cfg)) {
                    (void)snprintf(settings_status, sizeof(settings_status),
                                   "Saved preferences to %s", cfg_path);
                } else {
                    (void)snprintf(settings_status, sizeof(settings_status),
                                   "Failed to save %s", cfg_path);
                }
                settings_draw(app);
                return;
            } else if (x >= 208 && x < 348) {
                mw_ude_config cfg;
                mw_config_defaults(&cfg);
                mw_config_apply(&cfg);
                mw_wm()->panel_pos = MW_PANEL_BOTTOM;
                mw_wm()->workspace_count = 4;
                mw_wm()->snap_enabled = true;
                settings_dblclick_ms = 500;
                mw_desktop_set_wallpaper_path("");
                (void)snprintf(settings_status, sizeof(settings_status),
                               "Reset to default Breeze Dark / Nexus Wave");
                mw_ui_redraw_all();
                return;
            }
        }

        if (settings_tab == 0) {
            if (y >= 74 && y < 104) {
                for (i = 0; i < mw_theme_count(); i++) {
                    int bx = 16 + i * 128;
                    if (x >= bx && x < bx + 120) {
                        mw_theme_set(i);
                        (void)snprintf(settings_status, sizeof(settings_status),
                                       "Theme set to %s (click Save to persist)",
                                       mw_theme_name());
                        changed = true;
                        break;
                    }
                }
            } else if (y >= 146 && y < 216) {
                for (i = 0; i < mw_wallpaper_count(); i++) {
                    int col = i % 3;
                    int row = i / 3;
                    int bx = 16 + col * 172;
                    int by = 146 + row * 38;
                    if (x >= bx && x < bx + 162 && y >= by && y < by + 30) {
                        mw_wallpaper_set(i);
                        mw_desktop_set_wallpaper_path("");
                        (void)snprintf(settings_status, sizeof(settings_status),
                                       "Wallpaper set to %s", mw_wallpaper_name());
                        changed = true;
                        break;
                    }
                }
            } else if (y >= 260 && y < 290) {
                for (i = 0; i < mw_scale_count(); i++) {
                    int bx = 16 + i * 128;
                    if (x >= bx && x < bx + 120) {
                        mw_scale_set(i);
                        (void)snprintf(settings_status, sizeof(settings_status),
                                       "Scaling set to %s", mw_scale_name());
                        changed = true;
                        break;
                    }
                }
            }
        } else {
            if (y >= 74 && y < 104) {
                if (x >= 16 && x < 136) {
                    mw_wm()->panel_pos = MW_PANEL_BOTTOM;
                    changed = true;
                } else if (x >= 144 && x < 264) {
                    mw_wm()->panel_pos = MW_PANEL_TOP;
                    changed = true;
                }
            } else if (y >= 146 && y < 176) {
                for (i = 0; i < 4; i++) {
                    int bx = 16 + i * 68;
                    if (x >= bx && x < bx + 58) {
                        mw_wm()->workspace_count = i + 1;
                        if (mw_wm()->current_workspace >= mw_wm()->workspace_count)
                            mw_wm()->current_workspace = mw_wm()->workspace_count - 1;
                        changed = true;
                        break;
                    }
                }
            } else if (y >= 218 && y < 248) {
                static const int dbl_vals[3] = { 300, 500, 700 };
                for (i = 0; i < 3; i++) {
                    int bx = 16 + i * 128;
                    if (x >= bx && x < bx + 120) {
                        settings_dblclick_ms = dbl_vals[i];
                        settings_draw(app);
                        break;
                    }
                }
            } else if (y >= 290 && y < 320) {
                if (x >= 16 && x < 136) {
                    mw_wm()->snap_enabled = true;
                    settings_draw(app);
                } else if (x >= 144 && x < 264) {
                    mw_wm()->snap_enabled = false;
                    settings_draw(app);
                }
            }
        }
        if (changed)
            mw_ui_redraw_all();
    }
}

static void settings_open(mw_app *app)
{
    app->x = 340;
    app->y = 120;
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       SETTINGS_WIDTH, SETTINGS_HEIGHT, mw_theme_current()->window_bg))
        return;
    GrSetFocus(app->wid);
    settings_draw(app);
}

void mw_settings_register(void)
{
    memset(&settings_app, 0, sizeof(settings_app));
    settings_app.id = "settings";
    settings_app.title = "USettings";
    settings_app.subtitle = "Themes and wallpapers";
    settings_app.open_window = settings_open;
    settings_app.draw = settings_draw;
    settings_app.event = settings_event;
    mw_app_register(&settings_app);
}
