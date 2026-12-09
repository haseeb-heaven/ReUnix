/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "umate/umate_app.h"
#include "umate/umate_fs.h"
#include "umate/umate_theme.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PAINT_W 64
#define PAINT_H 40

static umate_app paint_app;
static uint32_t *paint_buf;
static int paint_color_idx;
static char paint_status[48] = "Click canvas to draw. Save -> /tmp/drawing.ppm";

static const uint32_t palette[6] = {
    UMATE_RGB(20, 20, 20), UMATE_RGB(220, 60, 60), UMATE_RGB(70, 200, 110),
    UMATE_RGB(60, 150, 240), UMATE_RGB(240, 200, 60), UMATE_RGB(255, 255, 255)
};

static void paint_clear(void)
{
    int i;
    if (paint_buf == NULL)
        return;
    for (i = 0; i < PAINT_W * PAINT_H; i++)
        paint_buf[i] = UMATE_RGB(255, 255, 255);
}

static void paint_save(void)
{
    char hdr[32];
    int hlen;

    if (paint_buf == NULL)
        return;
    hlen = snprintf(hdr, sizeof(hdr), "P3\n%d %d\n255\n", PAINT_W, PAINT_H);
    if (hlen > 0 && umate_fs_writefile("/tmp/drawing.ppm", hdr, hlen) >= 0)
        (void)snprintf(paint_status, sizeof(paint_status), "Saved /tmp/drawing.ppm");
}

static void paint_draw(umate_app *app, umate_canvas *cv, int x, int y, int w, int h)
{
    const umate_theme *th = umate_theme_current();
    int py;
    int px;
    int i;

    (void)app;
    if (paint_buf == NULL)
        return;
    umate_fill_rect(cv, x, y, w, h, th->window_bg);
    umate_fill_rect(cv, x, y, w, 34, th->panel);
    for (i = 0; i < 6; i++) {
        umate_fill_rect(cv, x + 8 + i * 28, y + 6, 22, 22, palette[i]);
        umate_frame_rect(cv, x + 8 + i * 28, y + 6, 22, 22,
                         paint_color_idx == i ? th->accent : th->border);
    }
    umate_draw_button(cv, x + 190, y + 5, 70, 24, "Clear", false, false);
    umate_draw_button(cv, x + 268, y + 5, 70, 24, "Save", false, true);

    for (py = 0; py < PAINT_H; py++) {
        for (px = 0; px < PAINT_W; px++) {
            umate_fill_rect(cv, x + 14 + px * 6, y + 42 + py * 6, 6, 6,
                            paint_buf[py * PAINT_W + px]);
        }
    }
    umate_fill_rect(cv, x, y + h - 22, w, 22, th->panel_hi);
    umate_draw_text_limited(cv, x + 10, y + h - 19, paint_status, (w - 20) / 8, th->panel_text);
}

static void paint_click(umate_app *app, int rx, int ry, int btn, bool dbl)
{
    (void)app;
    (void)btn;
    (void)dbl;
    if (paint_buf == NULL)
        return;
    if (ry < 34) {
        if (rx >= 8 && rx < 176)
            paint_color_idx = (rx - 8) / 28;
        else if (rx >= 190 && rx < 260)
            paint_clear();
        else if (rx >= 268 && rx < 338)
            paint_save();
    } else if (rx >= 14 && ry >= 42) {
        int px = (rx - 14) / 6;
        int py = (ry - 42) / 6;
        if (px >= 0 && px < PAINT_W && py >= 0 && py < PAINT_H) {
            paint_buf[py * PAINT_W + px] = palette[paint_color_idx];
            if (px + 1 < PAINT_W)
                paint_buf[py * PAINT_W + px + 1] = palette[paint_color_idx];
        }
    }
}

static void paint_open(umate_app *app)
{
    (void)app;
    if (paint_buf == NULL) {
        paint_buf = (uint32_t *)malloc(PAINT_W * PAINT_H * sizeof(uint32_t));
        paint_clear();
    }
}

static void paint_close(umate_app *app)
{
    (void)app;
    free(paint_buf);
    paint_buf = NULL;
}

void umate_paint_register(void)
{
    memset(&paint_app, 0, sizeof(paint_app));
    paint_app.id = "paint";
    paint_app.title = "UPaint";
    paint_app.subtitle = "Native True Unix paint";
    paint_app.cat = UMATE_CAT_GRAPHICS;
    paint_app.def_w = 416;
    paint_app.def_h = 316;
    paint_app.open_cb = paint_open;
    paint_app.draw_cb = paint_draw;
    paint_app.click_cb = paint_click;
    paint_app.close_cb = paint_close;
    umate_app_register(&paint_app);
}
