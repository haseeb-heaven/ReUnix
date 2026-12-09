/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "umate/umate_app.h"
#include "umate/umate_fs.h"
#include "umate/umate_theme.h"

#include <stdio.h>
#include <string.h>

static umate_app shot_app;
static char shot_status[64] = "Click Capture to write /tmp/screenshot.ppm";

static void shot_capture(void)
{
    char buf[128];
    int len = snprintf(buf, sizeof(buf),
                       "P3\n1280 720\n255\n# ReUnix MATE Desktop Snapshot\n");
    if (len > 0 && umate_fs_writefile("/tmp/screenshot.ppm", buf, len) >= 0)
        (void)snprintf(shot_status, sizeof(shot_status), "Saved /tmp/screenshot.ppm");
    else
        (void)snprintf(shot_status, sizeof(shot_status), "Failed to write /tmp/screenshot.ppm");
}

static void shot_draw(umate_app *app, umate_canvas *cv, int x, int y, int w, int h)
{
    const umate_theme *th = umate_theme_current();

    (void)app;
    umate_fill_rect(cv, x, y, w, h, th->window_bg);
    umate_fill_rect(cv, x, y, w, 34, th->panel);
    umate_draw_text(cv, x + 12, y + 9, "UScreenshot", th->panel_text);
    umate_draw_button(cv, x + 16, y + 52, 160, 28, "Capture Screen", false, true);
    umate_draw_button(cv, x + 188, y + 52, 140, 28, "Open UViewer", false, false);
    umate_fill_rect(cv, x, y + h - 22, w, 22, th->panel_hi);
    umate_draw_text_limited(cv, x + 10, y + h - 19, shot_status, (w - 20) / 8, th->panel_text);
}

static void shot_click(umate_app *app, int rx, int ry, int btn, bool dbl)
{
    (void)app;
    (void)btn;
    (void)dbl;
    if (ry >= 52 && ry < 80) {
        if (rx >= 16 && rx < 176)
            shot_capture();
        else if (rx >= 188 && rx < 328)
            umate_viewer_open_path("/tmp/screenshot.ppm");
    }
}

void umate_screenshot_register(void)
{
    memset(&shot_app, 0, sizeof(shot_app));
    shot_app.id = "screenshot";
    shot_app.title = "UScreenshot";
    shot_app.subtitle = "Screen capture utility";
    shot_app.cat = UMATE_CAT_ACCESSORIES;
    shot_app.def_w = 350;
    shot_app.def_h = 130;
    shot_app.draw_cb = shot_draw;
    shot_app.click_cb = shot_click;
    umate_app_register(&shot_app);
}
