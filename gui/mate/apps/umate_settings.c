/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "umate/umate_app.h"
#include "umate/umate_fs.h"
#include "umate/umate_theme.h"

#include <stdio.h>
#include <string.h>

static umate_app settings_app;
static char set_status[64] = "Changes apply live. Save to /home/reunix/.umate.conf";

static void settings_draw(umate_app *app, umate_canvas *cv, int x, int y, int w, int h)
{
    const umate_theme *th = umate_theme_current();
    int i;

    (void)app;
    umate_fill_rect(cv, x, y, w, h, th->window_bg);
    umate_fill_rect(cv, x, y, w, 34, th->panel);
    umate_draw_text(cv, x + 12, y + 9, "USettings / UControlCenter", th->panel_text);

    umate_draw_text(cv, x + 14, y + 46, "Desktop Theme (8 Palettes):", th->window_text);
    for (i = 0; i < umate_theme_count(); i++) {
        int col = i % 2;
        int row = i / 2;
        bool act = (umate_theme_index() == i);
        umate_draw_button(cv, x + 14 + col * 244, y + 68 + row * 32, 232, 26,
                          umate_theme_name_at(i), act, act);
    }

    umate_draw_text(cv, x + 14, y + 206, "Wallpaper Style:", th->window_text);
    for (i = 0; i < umate_wall_count(); i++) {
        int col = i % 2;
        int row = i / 2;
        bool act = (umate_wall_index() == i);
        umate_draw_button(cv, x + 14 + col * 244, y + 228 + row * 32, 232, 26,
                          umate_wall_name_at(i), act, act);
    }

    umate_draw_button(cv, x + 14, y + 306, 176, 28, "Save Preferences", false, true);
    umate_fill_rect(cv, x, y + h - 22, w, 22, th->panel_hi);
    umate_draw_text_limited(cv, x + 10, y + h - 19, set_status, (w - 20) / 8, th->panel_text);
}

static void settings_click(umate_app *app, int rx, int ry, int btn, bool dbl)
{
    int i;

    (void)app;
    (void)btn;
    (void)dbl;
    if (ry >= 68 && ry < 196) {
        for (i = 0; i < umate_theme_count(); i++) {
            int bx = 14 + (i % 2) * 244;
            int by = 68 + (i / 2) * 32;
            if (rx >= bx && rx < bx + 232 && ry >= by && ry < by + 26) {
                umate_theme_set(i);
                return;
            }
        }
    }
    if (ry >= 228 && ry < 292) {
        for (i = 0; i < umate_wall_count(); i++) {
            int bx = 14 + (i % 2) * 244;
            int by = 228 + (i / 2) * 32;
            if (rx >= bx && rx < bx + 232 && ry >= by && ry < by + 26) {
                umate_wall_set(i);
                return;
            }
        }
    }
    if (rx >= 14 && rx < 190 && ry >= 306 && ry < 334) {
        umate_config cfg;
        char buf[192];
        int len;
        umate_config_defaults(&cfg);
        cfg.theme_index = umate_theme_index();
        cfg.wall_index = umate_wall_index();
        len = umate_config_serialize(&cfg, buf, (int)sizeof(buf));
        if (len > 0 && umate_fs_writefile("/home/reunix/.umate.conf", buf, len) >= 0)
            (void)snprintf(set_status, sizeof(set_status), "Saved ~/.umate.conf");
        else
            (void)snprintf(set_status, sizeof(set_status), "Failed to save ~/.umate.conf");
    }
}

void umate_settings_register(void)
{
    memset(&settings_app, 0, sizeof(settings_app));
    settings_app.id = "settings";
    settings_app.title = "USettings";
    settings_app.subtitle = "MATE themes & wallpaper";
    settings_app.cat = UMATE_CAT_SYSTEM;
    settings_app.def_w = 516;
    settings_app.def_h = 376;
    settings_app.draw_cb = settings_draw;
    settings_app.click_cb = settings_click;
    umate_app_register(&settings_app);
}
