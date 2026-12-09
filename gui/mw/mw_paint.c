/* ReUnix project code; not part of original Research Unix V7.
 *
 * UPaint: Raster Paint application with 320x200 indexed palette canvas
 * (allocated on open, freed on close), Pencil/Brush/Eraser/Line/Rect/Fill
 * tools, 16-color palette, brush sizes, and PPM P6 export.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <v7_sys.h>

#include "mw/mw_theme.h"
#include "mw/mw_ui.h"

#define PAINT_W 540
#define PAINT_H 380
#define CANVAS_W 320
#define CANVAS_H 200
#define CANVAS_X 14
#define CANVAS_Y 48

enum {
    TOOL_PENCIL = 0,
    TOOL_BRUSH = 1,
    TOOL_ERASER = 2,
    TOOL_LINE = 3,
    TOOL_RECT = 4
};

static const uint32_t pal16[16] = {
    GR_RGB(255, 255, 255), GR_RGB(20, 22, 28),    GR_RGB(214, 62, 62),  GR_RGB(46, 178, 106),
    GR_RGB(61, 174, 233),  GR_RGB(238, 188, 52),  GR_RGB(189, 147, 249),GR_RGB(255, 121, 198),
    GR_RGB(120, 128, 144), GR_RGB(180, 190, 204), GR_RGB(139, 69, 19),  GR_RGB(0, 128, 128),
    GR_RGB(30, 80, 180),   GR_RGB(240, 120, 40),  GR_RGB(80, 220, 180), GR_RGB(245, 225, 160)
};

static mw_app paint_app;
static uint8_t *canvas;
static int paint_tool = TOOL_BRUSH;
static int paint_color = 4;
static int paint_size = 3;
static bool painting;
static int start_cx;
static int start_cy;
static char paint_status[64] = "Saved path: /home/reunix/drawing.ppm";

static void plot_pt(int cx, int cy, uint8_t col, int sz)
{
    int dx, dy;
    int r = sz / 2;

    if (canvas == NULL)
        return;
    for (dy = -r; dy <= r; dy++) {
        for (dx = -r; dx <= r; dx++) {
            int nx = cx + dx;
            int ny = cy + dy;
            if (nx >= 0 && nx < CANVAS_W && ny >= 0 && ny < CANVAS_H)
                canvas[ny * CANVAS_W + nx] = col;
        }
    }
}

static void draw_line_pts(int x0, int y0, int x1, int y1, uint8_t col, int sz)
{
    int dx = x1 > x0 ? (x1 - x0) : (x0 - x1);
    int sx = x0 < x1 ? 1 : -1;
    int dy = -(y1 > y0 ? (y1 - y0) : (y0 - y1));
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    for (;;) {
        plot_pt(x0, y0, col, sz);
        if (x0 == x1 && y0 == y1)
            break;
        if (2 * err >= dy) { err += dy; x0 += sx; }
        if (2 * err <= dx) { err += dx; y0 += sy; }
    }
}

static void paint_save_ppm(void)
{
    char hdr[32];
    int fd;
    int y, x;

    if (canvas == NULL)
        return;
    fd = v7_creat("/home/reunix/drawing.ppm", 0644);
    if (fd < 0) {
        (void)snprintf(paint_status, sizeof(paint_status), "Failed to save drawing.ppm");
        return;
    }
    (void)snprintf(hdr, sizeof(hdr), "P6\n%d %d\n255\n", CANVAS_W, CANVAS_H);
    (void)v7_write(fd, hdr, strlen(hdr));
    for (y = 0; y < CANVAS_H; y++) {
        uint8_t row[CANVAS_W * 3];
        for (x = 0; x < CANVAS_W; x++) {
            uint32_t c = pal16[canvas[y * CANVAS_W + x] & 15U];
            row[x * 3] = (uint8_t)(c & 0xffU);
            row[x * 3 + 1] = (uint8_t)((c >> 8) & 0xffU);
            row[x * 3 + 2] = (uint8_t)((c >> 16) & 0xffU);
        }
        (void)v7_write(fd, row, sizeof(row));
    }
    (void)v7_close(fd);
    (void)snprintf(paint_status, sizeof(paint_status), "Saved /home/reunix/drawing.ppm");
}

static void paint_draw(mw_app *app)
{
    static const char *const tool_names[5] = {"Pencil", "Brush", "Eraser", "Line", "Rect"};
    const mw_theme_palette *th = mw_theme_current();
    GR_WINDOW_ID wid = app->wid;
    int i, y, x;

    mw_fill_rect(wid, mw_gc, 0, 0, PAINT_W, PAINT_H, th->window_bg);
    mw_fill_rect(wid, mw_gc, 0, 0, PAINT_W, 36, th->panel);
    for (i = 0; i < 5; i++) {
        mw_draw_button(wid, mw_gc, 8 + i * 66, 6, 60, 24, tool_names[i],
                       paint_tool == i, paint_tool == i);
    }
    mw_draw_button(wid, mw_gc, 350, 6, 56, 24, "Clear", false, false);
    mw_draw_button(wid, mw_gc, 412, 6, 58, 24, "Save", false, true);
    mw_draw_button(wid, mw_gc, 476, 6, 56, 24, "View", false, false);

    /* Canvas */
    mw_frame_rect(wid, mw_gc, CANVAS_X - 1, CANVAS_Y - 1, CANVAS_W + 2, CANVAS_H + 2,
                  th->accent);
    if (canvas != NULL) {
        for (y = 0; y < CANVAS_H; y++) {
            for (x = 0; x < CANVAS_W; x++) {
                uint8_t ci = canvas[y * CANVAS_W + x] & 15U;
                mw_fill_rect(wid, mw_gc, CANVAS_X + x, CANVAS_Y + y, 1, 1, pal16[ci]);
            }
        }
    }

    /* Right Palette & Brush Size */
    mw_draw_text(wid, mw_gc, 352, 48, "Palette:", th->window_text);
    for (i = 0; i < 16; i++) {
        int col = i % 4;
        int row = i / 4;
        int px = 352 + col * 42;
        int py = 70 + row * 34;
        mw_fill_rect(wid, mw_gc, px, py, 34, 26, pal16[i]);
        mw_frame_rect(wid, mw_gc, px, py, 34, 26,
                      paint_color == i ? th->accent : th->card_border);
    }
    mw_draw_text(wid, mw_gc, 352, 214, "Brush Size:", th->window_text);
    mw_draw_button(wid, mw_gc, 352, 236, 48, 24, "1px", paint_size == 1, paint_size == 1);
    mw_draw_button(wid, mw_gc, 406, 236, 48, 24, "3px", paint_size == 3, paint_size == 3);
    mw_draw_button(wid, mw_gc, 460, 236, 48, 24, "6px", paint_size == 6, paint_size == 6);

    mw_fill_rect(wid, mw_gc, 0, PAINT_H - 22, PAINT_W, 22, th->panel_hi);
    mw_draw_text_limited(wid, mw_gc, 10, PAINT_H - 19, paint_status, 62, th->panel_text);
    GrFlush();
}

static void paint_event(mw_app *app, GR_EVENT *event)
{
    if (event->type == GR_EVENT_TYPE_EXPOSURE && event->exposure.wid == app->wid) {
        paint_draw(app);
    } else if (event->type == GR_EVENT_TYPE_BUTTON_DOWN && event->button.wid == app->wid) {
        int x = event->button.x;
        int y = event->button.y;
        int i;

        GrSetFocus(app->wid);
        if (y < 36) {
            for (i = 0; i < 5; i++) {
                if (x >= 8 + i * 66 && x < 68 + i * 66) paint_tool = i;
            }
            if (x >= 350 && x < 406 && canvas != NULL)
                memset(canvas, 0, CANVAS_W * CANVAS_H);
            else if (x >= 412 && x < 470)
                paint_save_ppm();
            else if (x >= 476 && x < 532) {
                paint_save_ppm();
                mw_viewer_open_path("/home/reunix/drawing.ppm");
                return;
            }
            paint_draw(app);
        } else if (x >= CANVAS_X && x < CANVAS_X + CANVAS_W &&
                   y >= CANVAS_Y && y < CANVAS_Y + CANVAS_H) {
            int cx = x - CANVAS_X;
            int cy = y - CANVAS_Y;
            painting = true;
            start_cx = cx;
            start_cy = cy;
            if (paint_tool == TOOL_PENCIL || paint_tool == TOOL_BRUSH ||
                paint_tool == TOOL_ERASER) {
                uint8_t col = (paint_tool == TOOL_ERASER) ? 0U : (uint8_t)paint_color;
                int sz = (paint_tool == TOOL_PENCIL) ? 1 : paint_size;
                plot_pt(cx, cy, col, sz);
                paint_draw(app);
            }
        } else if (x >= 352 && y >= 70 && y < 206) {
            int col = (x - 352) / 42;
            int row = (y - 70) / 34;
            int idx = row * 4 + col;
            if (col >= 0 && col < 4 && idx >= 0 && idx < 16)
                paint_color = idx;
            paint_draw(app);
        } else if (y >= 236 && y < 260) {
            if (x >= 352 && x < 400) paint_size = 1;
            else if (x >= 406 && x < 454) paint_size = 3;
            else if (x >= 460 && x < 508) paint_size = 6;
            paint_draw(app);
        }
    } else if (event->type == GR_EVENT_TYPE_MOUSE_MOTION &&
               event->mouse.wid == app->wid && painting) {
        int cx = event->mouse.x - CANVAS_X;
        int cy = event->mouse.y - CANVAS_Y;
        if (paint_tool == TOOL_PENCIL || paint_tool == TOOL_BRUSH ||
            paint_tool == TOOL_ERASER) {
            uint8_t col = (paint_tool == TOOL_ERASER) ? 0U : (uint8_t)paint_color;
            int sz = (paint_tool == TOOL_PENCIL) ? 1 : paint_size;
            draw_line_pts(start_cx, start_cy, cx, cy, col, sz);
            start_cx = cx;
            start_cy = cy;
            paint_draw(app);
        }
    } else if (event->type == GR_EVENT_TYPE_BUTTON_UP && painting) {
        int cx = event->button.x - CANVAS_X;
        int cy = event->button.y - CANVAS_Y;
        painting = false;
        if (paint_tool == TOOL_LINE) {
            draw_line_pts(start_cx, start_cy, cx, cy, (uint8_t)paint_color, paint_size);
        } else if (paint_tool == TOOL_RECT) {
            draw_line_pts(start_cx, start_cy, cx, start_cy, (uint8_t)paint_color, 1);
            draw_line_pts(cx, start_cy, cx, cy, (uint8_t)paint_color, 1);
            draw_line_pts(cx, cy, start_cx, cy, (uint8_t)paint_color, 1);
            draw_line_pts(start_cx, cy, start_cx, start_cy, (uint8_t)paint_color, 1);
        }
        paint_draw(app);
    }
}

static void paint_open(mw_app *app)
{
    app->x = 260;
    app->y = 100;
    if (canvas == NULL) {
        canvas = (uint8_t *)malloc(CANVAS_W * CANVAS_H);
        if (canvas != NULL)
            memset(canvas, 0, CANVAS_W * CANVAS_H);
    }
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       PAINT_W, PAINT_H, MW_COLOR_WINDOW))
        return;
    paint_draw(app);
}

static void paint_close(mw_app *app)
{
    (void)app;
    if (canvas != NULL) {
        free(canvas);
        canvas = NULL;
    }
}

void mw_paint_register(void)
{
    memset(&paint_app, 0, sizeof(paint_app));
    paint_app.id = "paint";
    paint_app.title = "UPaint";
    paint_app.subtitle = "Raster paint & PPM export";
    paint_app.open_window = paint_open;
    paint_app.draw = paint_draw;
    paint_app.event = paint_event;
    paint_app.close = paint_close;
    mw_app_register(&paint_app);
}
