/* ReUnix project code; not part of original Research Unix V7.
 *
 * UScreenshot: Captures the live 1280x720 Nano-X screen row-by-row
 * via GrReadArea to /home/reunix/shot.ppm and opens it in UViewer.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <v7_sys.h>

#include "mw/mw_theme.h"
#include "mw/mw_ui.h"

#define SHOT_W 340
#define SHOT_H 160

static mw_app shot_app;
static char shot_status[64] = "Ready to capture 1280x720 screen.";

static void capture_screen_ppm(void)
{
    char hdr[32];
    int fd = v7_creat("/home/reunix/shot.ppm", 0644);
    int y, x;

    if (fd < 0) {
        (void)snprintf(shot_status, sizeof(shot_status), "Failed to create shot.ppm");
        return;
    }
    (void)snprintf(hdr, sizeof(hdr), "P6\n%d %d\n255\n", MW_SCREEN_WIDTH, MW_SCREEN_HEIGHT);
    (void)v7_write(fd, hdr, strlen(hdr));
    for (y = 0; y < MW_SCREEN_HEIGHT; y++) {
        GR_PIXELVAL pix[MW_SCREEN_WIDTH];
        uint8_t row[MW_SCREEN_WIDTH * 3];
        GrReadArea(GR_ROOT_WINDOW_ID, 0, y, MW_SCREEN_WIDTH, 1, pix);
        for (x = 0; x < MW_SCREEN_WIDTH; x++) {
            uint32_t c = (uint32_t)pix[x];
            row[x * 3] = (uint8_t)((c >> 16) & 0xffU);
            row[x * 3 + 1] = (uint8_t)((c >> 8) & 0xffU);
            row[x * 3 + 2] = (uint8_t)(c & 0xffU);
        }
        (void)v7_write(fd, row, sizeof(row));
    }
    (void)v7_close(fd);
    (void)snprintf(shot_status, sizeof(shot_status), "Saved /home/reunix/shot.ppm");
}

static void shot_draw(mw_app *app)
{
    const mw_theme_palette *th = mw_theme_current();

    mw_fill_rect(app->wid, mw_gc, 0, 0, SHOT_W, SHOT_H, th->window_bg);
    mw_fill_rect(app->wid, mw_gc, 0, 0, SHOT_W, 34, th->panel);
    mw_draw_text(app->wid, mw_gc, 14, 9, "UScreenshot", th->accent);
    mw_draw_text_limited(app->wid, mw_gc, 14, 50, shot_status, 40, th->window_text);
    mw_draw_button(app->wid, mw_gc, 14, 90, 150, 30, "Capture Screen", false, true);
    mw_draw_button(app->wid, mw_gc, 176, 90, 150, 30, "Open in UViewer", false, false);
    GrFlush();
}

static void shot_event(mw_app *app, GR_EVENT *event)
{
    if (event->type == GR_EVENT_TYPE_EXPOSURE && event->exposure.wid == app->wid) {
        shot_draw(app);
    } else if (event->type == GR_EVENT_TYPE_BUTTON_DOWN && event->button.wid == app->wid) {
        int x = event->button.x;
        int y = event->button.y;

        GrSetFocus(app->wid);
        if (y >= 90 && y < 120) {
            if (x >= 14 && x < 164) {
                capture_screen_ppm();
                shot_draw(app);
            } else if (x >= 176 && x < 326) {
                mw_viewer_open_path("/home/reunix/shot.ppm");
            }
        }
    }
}

static void shot_open(mw_app *app)
{
    app->x = 460;
    app->y = 220;
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       SHOT_W, SHOT_H, MW_COLOR_WINDOW))
        return;
    shot_draw(app);
}

void mw_screenshot_register(void)
{
    memset(&shot_app, 0, sizeof(shot_app));
    shot_app.id = "screenshot";
    shot_app.title = "UScreenshot";
    shot_app.subtitle = "Capture screen to PPM";
    shot_app.open_window = shot_open;
    shot_app.draw = shot_draw;
    shot_app.event = shot_event;
    mw_app_register(&shot_app);
}
