/* ReUnix project code; not part of original Research Unix V7.
 *
 * USettings: UDE Desktop Settings Center for selecting among 12 themes,
 * built-in wallpapers, scaling modes, panel layout, workspaces, and input
 * settings, persisted to per-user ~/.ude.conf.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "mw/mw_config.h"
#include "mw/mw_theme.h"
#include "mw/mw_ui.h"

#define SETTINGS_WIDTH 640
#define SETTINGS_HEIGHT 460

static mw_app settings_app;
static int settings_tab = 0; /* 0 = Appearance, 1 = Workspace */
static int settings_dblclick_ms = 500;
static char settings_status[72] = "Changes apply live. Click Save Preferences to persist.";

static void settings_draw(mw_app *app)
{
    const mw_theme_palette *th = mw_theme_current();
    GR_WINDOW_ID wid = app->wid;
    char summary[72];
    int i;

    mw_fill_rect(wid, mw_gc, 0, 0, SETTINGS_WIDTH, SETTINGS_HEIGHT, th->window_bg);
    mw_fill_rect(wid, mw_gc, 0, 0, SETTINGS_WIDTH, 38, th->panel);
    mw_fill_rect(wid, mw_gc, 0, 36, SETTINGS_WIDTH, 2, th->accent);
    mw_draw_text(wid, mw_gc, 14, 11, "UDE Desktop Settings", th->panel_text);
    mw_draw_button(wid, mw_gc, 390, 7, 112, 24, "Appearance",
                   settings_tab == 0, settings_tab == 0);
    mw_draw_button(wid, mw_gc, 510, 7, 116, 24, "Workspace",
                   settings_tab == 1, settings_tab == 1);

    if (settings_tab == 0) {
        /* 12-Theme 4x3 Grid */
        mw_draw_text(wid, mw_gc, 16, 48, "Desktop Theme (12 palettes):", th->window_text);
        for (i = 0; i < mw_theme_count(); i++) {
            int col = i % 4;
            int row = i / 4;
            int bx = 16 + col * 154;
            int by = 68 + row * 34;
            bool active = (mw_theme_index() == i);
            mw_draw_button(wid, mw_gc, bx, by, 146, 28, mw_theme_name_at(i), active, active);
        }

        /* Wallpaper Section */
        mw_draw_text(wid, mw_gc, 16, 178, "Wallpaper Design:", th->window_text);
        for (i = 0; i < mw_wallpaper_count(); i++) {
            int col = i % 3;
            int row = i / 3;
            int bx = 16 + col * 204;
            int by = 198 + row * 34;
            bool active = (mw_wallpaper_index() == i);
            mw_draw_button(wid, mw_gc, bx, by, 194, 28, mw_wallpaper_name_at(i), active, active);
        }

        /* Scaling Mode Section */
        mw_draw_text(wid, mw_gc, 16, 272, "Wallpaper Scaling Mode:", th->window_text);
        for (i = 0; i < mw_scale_count(); i++) {
            int bx = 16 + i * 154;
            bool active = (mw_scale_index() == i);
            mw_draw_button(wid, mw_gc, bx, 292, 146, 28, mw_scale_name_at(i), active, active);
        }

        /* Active Summary Card */
        mw_fill_rect(wid, mw_gc, 16, 334, SETTINGS_WIDTH - 32, 42, th->card);
        mw_frame_rect(wid, mw_gc, 16, 334, SETTINGS_WIDTH - 32, 42, th->card_border);
        (void)snprintf(summary, sizeof(summary), "Active: %s  |  %s (%s)",
                       mw_theme_name(), mw_wallpaper_name(), mw_scale_name());
        mw_draw_text_limited(wid, mw_gc, 26, 347, summary, 72, th->panel_text);
    } else {
        const mw_wm_state *wm = mw_wm();
        static const int dbl_vals[3] = { 300, 500, 700 };
        static const char *const dbl_lbls[3] = { "300 ms", "500 ms", "700 ms" };

        mw_draw_text(wid, mw_gc, 16, 52, "Panel Layout:", th->window_text);
        mw_draw_button(wid, mw_gc, 16, 76, 170, 30, "Bottom (KDE)",
                       wm->panel_pos == MW_PANEL_BOTTOM, wm->panel_pos == MW_PANEL_BOTTOM);
        mw_draw_button(wid, mw_gc, 198, 76, 170, 30, "Top (GNOME)",
                       wm->panel_pos == MW_PANEL_TOP, wm->panel_pos == MW_PANEL_TOP);

        mw_draw_text(wid, mw_gc, 16, 124, "Virtual Desktops:", th->window_text);
        for (i = 0; i < 4; i++) {
            char nbuf[8];
            (void)snprintf(nbuf, sizeof(nbuf), "%d", i + 1);
            mw_draw_button(wid, mw_gc, 16 + i * 74, 148, 64, 30, nbuf,
                           wm->workspace_count == i + 1, wm->workspace_count == i + 1);
        }

        mw_draw_text(wid, mw_gc, 16, 196, "Double-Click Speed:", th->window_text);
        for (i = 0; i < 3; i++) {
            mw_draw_button(wid, mw_gc, 16 + i * 144, 220, 134, 30, dbl_lbls[i],
                           settings_dblclick_ms == dbl_vals[i],
                           settings_dblclick_ms == dbl_vals[i]);
        }

        mw_draw_text(wid, mw_gc, 16, 268, "Window Snapping & Tiling:", th->window_text);
        mw_draw_button(wid, mw_gc, 16, 292, 140, 30, "Enabled",
                       wm->snap_enabled, wm->snap_enabled);
        mw_draw_button(wid, mw_gc, 168, 292, 140, 30, "Disabled",
                       !wm->snap_enabled, !wm->snap_enabled);
    }

    /* Action Buttons */
    mw_draw_button(wid, mw_gc, 16, 392, 190, 32, "Save Preferences", false, true);
    mw_draw_button(wid, mw_gc, 218, 392, 150, 32, "Reset Defaults", false, false);

    mw_fill_rect(wid, mw_gc, 0, SETTINGS_HEIGHT - 22, SETTINGS_WIDTH, 22, th->panel_hi);
    mw_draw_text_limited(wid, mw_gc, 10, SETTINGS_HEIGHT - 19, settings_status, 74,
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
        if (y >= 7 && y < 31) {
            if (x >= 390 && x < 502) {
                settings_tab = 0;
                settings_draw(app);
                return;
            } else if (x >= 510 && x < 626) {
                settings_tab = 1;
                settings_draw(app);
                return;
            }
        }
        if (y >= 392 && y < 424) {
            if (x >= 16 && x < 206) {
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
            } else if (x >= 218 && x < 368) {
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
            if (y >= 68 && y < 170) {
                for (i = 0; i < mw_theme_count(); i++) {
                    int col = i % 4;
                    int row = i / 4;
                    int bx = 16 + col * 154;
                    int by = 68 + row * 34;
                    if (x >= bx && x < bx + 146 && y >= by && y < by + 28) {
                        mw_theme_set(i);
                        (void)snprintf(settings_status, sizeof(settings_status),
                                       "Theme set to %s (click Save to persist)",
                                       mw_theme_name());
                        changed = true;
                        break;
                    }
                }
            } else if (y >= 198 && y < 266) {
                for (i = 0; i < mw_wallpaper_count(); i++) {
                    int col = i % 3;
                    int row = i / 3;
                    int bx = 16 + col * 204;
                    int by = 198 + row * 34;
                    if (x >= bx && x < bx + 194 && y >= by && y < by + 28) {
                        mw_wallpaper_set(i);
                        mw_desktop_set_wallpaper_path("");
                        (void)snprintf(settings_status, sizeof(settings_status),
                                       "Wallpaper set to %s", mw_wallpaper_name());
                        changed = true;
                        break;
                    }
                }
            } else if (y >= 292 && y < 320) {
                for (i = 0; i < mw_scale_count(); i++) {
                    int bx = 16 + i * 154;
                    if (x >= bx && x < bx + 146) {
                        mw_scale_set(i);
                        (void)snprintf(settings_status, sizeof(settings_status),
                                       "Scaling set to %s", mw_scale_name());
                        changed = true;
                        break;
                    }
                }
            }
        } else {
            if (y >= 76 && y < 106) {
                if (x >= 16 && x < 186) {
                    mw_wm()->panel_pos = MW_PANEL_BOTTOM;
                    changed = true;
                } else if (x >= 198 && x < 368) {
                    mw_wm()->panel_pos = MW_PANEL_TOP;
                    changed = true;
                }
            } else if (y >= 148 && y < 178) {
                for (i = 0; i < 4; i++) {
                    int bx = 16 + i * 74;
                    if (x >= bx && x < bx + 64) {
                        mw_wm()->workspace_count = i + 1;
                        if (mw_wm()->current_workspace >= mw_wm()->workspace_count)
                            mw_wm()->current_workspace = mw_wm()->workspace_count - 1;
                        changed = true;
                        break;
                    }
                }
            } else if (y >= 220 && y < 250) {
                static const int dbl_vals[3] = { 300, 500, 700 };
                for (i = 0; i < 3; i++) {
                    int bx = 16 + i * 144;
                    if (x >= bx && x < bx + 134) {
                        settings_dblclick_ms = dbl_vals[i];
                        settings_draw(app);
                        break;
                    }
                }
            } else if (y >= 292 && y < 322) {
                if (x >= 16 && x < 156) {
                    mw_wm()->snap_enabled = true;
                    settings_draw(app);
                } else if (x >= 168 && x < 308) {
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
    app->x = 300;
    app->y = 100;
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       SETTINGS_WIDTH, SETTINGS_HEIGHT, MW_COLOR_WINDOW))
        return;
    settings_draw(app);
}

void mw_settings_register(void)
{
    memset(&settings_app, 0, sizeof(settings_app));
    settings_app.id = "settings";
    settings_app.title = "USettings";
    settings_app.subtitle = "12 themes, wallpapers & layout";
    settings_app.open_window = settings_open;
    settings_app.draw = settings_draw;
    settings_app.event = settings_event;
    mw_app_register(&settings_app);
}
