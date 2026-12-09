/* ReUnix project code; not part of original Research Unix V7.
 *
 * UViewer: GPicView-inspired Image Viewer supporting streaming PPM (P6/P3)
 * and 24-bit uncompressed BMP images over V7 syscalls.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <v7_sys.h>

#include "mw/mw_fs.h"
#include "mw/mw_shellutil.h"
#include "mw/mw_theme.h"
#include "mw/mw_ui.h"

#define VIEWER_W 600
#define VIEWER_H 440
#define VIEWER_CANVAS_X 12
#define VIEWER_CANVAS_Y 44
#define VIEWER_CANVAS_W (VIEWER_W - 24)
#define VIEWER_CANVAS_H (VIEWER_H - 74)

static mw_app viewer_app;
static char viewer_path[MW_PATH_MAX];
static int viewer_img_w;
static int viewer_img_h;
static int viewer_zoom_pct = 100; /* 0 = fit, 50, 100, 200 */
static char viewer_fmt[16] = "None";
static char viewer_status[72] = "Open a .ppm or .bmp image from UFiles or UPaint";

static bool is_img_file(const char *name)
{
    size_t n = strlen(name);
    return (n >= 4 && (strcmp(name + n - 4, ".ppm") == 0 ||
                       strcmp(name + n - 4, ".bmp") == 0));
}

static int next_token(int fd, char *tok, int cap)
{
    unsigned char ch;
    int len = 0;

    while (v7_read(fd, &ch, 1) == 1) {
        if (ch == '#') {
            while (v7_read(fd, &ch, 1) == 1 && ch != '\n') {}
            continue;
        }
        if (ch > ' ') {
            tok[len++] = (char)ch;
            break;
        }
    }
    if (len == 0)
        return 0;
    while (len + 1 < cap && v7_read(fd, &ch, 1) == 1) {
        if (ch <= ' ')
            break;
        tok[len++] = (char)ch;
    }
    tok[len] = '\0';
    return 1;
}

static void viewer_draw(mw_app *app)
{
    const mw_theme_palette *th = mw_theme_current();
    GR_WINDOW_ID wid = app->wid;
    char info[48];
    int fd;

    mw_fill_rect(wid, mw_gc, 0, 0, VIEWER_W, VIEWER_H, th->window_bg);
    mw_fill_rect(wid, mw_gc, 0, 0, VIEWER_W, 34, th->panel);
    mw_draw_button(wid, mw_gc, 8, 5, 58, 24, "Prev", false, false);
    mw_draw_button(wid, mw_gc, 72, 5, 58, 24, "Next", false, false);
    mw_draw_button(wid, mw_gc, 140, 5, 54, 24, "50%", viewer_zoom_pct == 50, false);
    mw_draw_button(wid, mw_gc, 200, 5, 58, 24, "100%", viewer_zoom_pct == 100, false);
    mw_draw_button(wid, mw_gc, 264, 5, 58, 24, "200%", viewer_zoom_pct == 200, false);
    mw_draw_button(wid, mw_gc, 328, 5, 54, 24, "Fit", viewer_zoom_pct == 0, viewer_zoom_pct == 0);
    mw_draw_button(wid, mw_gc, 392, 5, 68, 24, "Reload", false, true);

    mw_fill_rect(wid, mw_gc, VIEWER_CANVAS_X, VIEWER_CANVAS_Y, VIEWER_CANVAS_W,
                 VIEWER_CANVAS_H, th->panel);
    mw_frame_rect(wid, mw_gc, VIEWER_CANVAS_X, VIEWER_CANVAS_Y, VIEWER_CANVAS_W,
                  VIEWER_CANVAS_H, th->card_border);

    viewer_img_w = 0;
    viewer_img_h = 0;
    fd = (viewer_path[0] != '\0') ? v7_open(viewer_path, V7_O_RDONLY) : -1;
    if (fd >= 0) {
        unsigned char hdr[54];
        int n = v7_read(fd, hdr, 2);
        if (n == 2 && hdr[0] == 'P' && (hdr[1] == '6' || hdr[1] == '3')) {
            bool binary = (hdr[1] == '6');
            char t1[16], t2[16], t3[16];
            (void)snprintf(viewer_fmt, sizeof(viewer_fmt), binary ? "PPM P6" : "PPM P3");
            if (next_token(fd, t1, sizeof(t1)) &&
                next_token(fd, t2, sizeof(t2)) &&
                next_token(fd, t3, sizeof(t3))) {
                int iw = atoi(t1);
                int ih = atoi(t2);
                int maxv = atoi(t3);
                if (iw > 0 && ih > 0 && iw <= 1280 && ih <= 720 && maxv > 0) {
                    int dw, dh, ox, oy;
                    int x, y;
                    int step_x = 1, step_y = 1;
                    viewer_img_w = iw;
                    viewer_img_h = ih;
                    if (viewer_zoom_pct == 0) {
                        dw = VIEWER_CANVAS_W - 8;
                        dh = (ih * dw) / iw;
                        if (dh > VIEWER_CANVAS_H - 8) {
                            dh = VIEWER_CANVAS_H - 8;
                            dw = (iw * dh) / ih;
                        }
                    } else {
                        dw = (iw * viewer_zoom_pct) / 100;
                        dh = (ih * viewer_zoom_pct) / 100;
                    }
                    if (dw > VIEWER_CANVAS_W - 8) dw = VIEWER_CANVAS_W - 8;
                    if (dh > VIEWER_CANVAS_H - 8) dh = VIEWER_CANVAS_H - 8;
                    ox = VIEWER_CANVAS_X + (VIEWER_CANVAS_W - dw) / 2;
                    oy = VIEWER_CANVAS_Y + (VIEWER_CANVAS_H - dh) / 2;
                    if (iw > VIEWER_CANVAS_W) step_x = (iw + VIEWER_CANVAS_W - 1) / VIEWER_CANVAS_W;
                    if (ih > VIEWER_CANVAS_H) step_y = (ih + VIEWER_CANVAS_H - 1) / VIEWER_CANVAS_H;

                    for (y = 0; y < ih; y++) {
                        unsigned char rowbuf[3 * 1280];
                        if (binary) {
                            int need = iw * 3;
                            int got = 0;
                            while (got < need) {
                                int r = v7_read(fd, rowbuf + got, (size_t)(need - got));
                                if (r <= 0) break;
                                got += r;
                            }
                            if ((y % step_y) != 0) continue;
                            for (x = 0; x < iw; x += step_x) {
                                int dx = ox + (x * dw) / iw;
                                int dy = oy + (y * dh) / ih;
                                int pw = (dw / iw) + 1;
                                int ph = (dh / ih) + 1;
                                unsigned char *p = &rowbuf[x * 3];
                                mw_fill_rect(wid, mw_gc, dx, dy, pw, ph,
                                             GR_RGB(p[0], p[1], p[2]));
                            }
                        } else {
                            for (x = 0; x < iw; x++) {
                                char rtok[8], gtok[8], btok[8];
                                if (!next_token(fd, rtok, sizeof(rtok)) ||
                                    !next_token(fd, gtok, sizeof(gtok)) ||
                                    !next_token(fd, btok, sizeof(btok)))
                                    break;
                                if ((y % step_y) == 0 && (x % step_x) == 0) {
                                    int dx = ox + (x * dw) / iw;
                                    int dy = oy + (y * dh) / ih;
                                    mw_fill_rect(wid, mw_gc, dx, dy, (dw / iw) + 1,
                                                 (dh / ih) + 1,
                                                 GR_RGB(atoi(rtok), atoi(gtok), atoi(btok)));
                                }
                            }
                        }
                    }
                }
            }
        } else if (n == 2 && hdr[0] == 'B' && hdr[1] == 'M') {
            if (v7_read(fd, hdr + 2, 52) == 52) {
                uint32_t off = (uint32_t)hdr[10] | ((uint32_t)hdr[11] << 8) |
                               ((uint32_t)hdr[12] << 16) | ((uint32_t)hdr[13] << 24);
                int iw = (int)((uint32_t)hdr[18] | ((uint32_t)hdr[19] << 8) |
                               ((uint32_t)hdr[20] << 16) | ((uint32_t)hdr[21] << 24));
                int ih = (int)((uint32_t)hdr[22] | ((uint32_t)hdr[23] << 8) |
                               ((uint32_t)hdr[24] << 16) | ((uint32_t)hdr[25] << 24));
                uint16_t bpp = (uint16_t)hdr[28] | ((uint16_t)hdr[29] << 8);
                (void)snprintf(viewer_fmt, sizeof(viewer_fmt), "BMP %dbpp", (int)bpp);
                if (bpp == 24 && iw > 0 && ih > 0 && iw <= 1280 && ih <= 720) {
                    int stride = (iw * 3 + 3) & ~3;
                    int dw = (viewer_zoom_pct == 0) ? (VIEWER_CANVAS_W - 8)
                                                    : ((iw * viewer_zoom_pct) / 100);
                    int dh = (viewer_zoom_pct == 0) ? ((ih * dw) / iw)
                                                    : ((ih * viewer_zoom_pct) / 100);
                    int ox, oy, y, x;
                    viewer_img_w = iw;
                    viewer_img_h = ih;
                    if (dh > VIEWER_CANVAS_H - 8) {
                        dh = VIEWER_CANVAS_H - 8;
                        if (viewer_zoom_pct == 0) dw = (iw * dh) / ih;
                    }
                    if (dw > VIEWER_CANVAS_W - 8) dw = VIEWER_CANVAS_W - 8;
                    ox = VIEWER_CANVAS_X + (VIEWER_CANVAS_W - dw) / 2;
                    oy = VIEWER_CANVAS_Y + (VIEWER_CANVAS_H - dh) / 2;
                    (void)v7_lseek(fd, (int32_t)off, 0);
                    for (y = 0; y < ih; y++) {
                        unsigned char rowbuf[3 * 1280 + 4];
                        int got = 0;
                        while (got < stride) {
                            int r = v7_read(fd, rowbuf + got, (size_t)(stride - got));
                            if (r <= 0) break;
                            got += r;
                        }
                        for (x = 0; x < iw; x++) {
                            int dx = ox + (x * dw) / iw;
                            int dy = oy + ((ih - 1 - y) * dh) / ih;
                            unsigned char *p = &rowbuf[x * 3];
                            mw_fill_rect(wid, mw_gc, dx, dy, (dw / iw) + 1,
                                         (dh / ih) + 1, GR_RGB(p[2], p[1], p[0]));
                        }
                    }
                }
            }
        }
        (void)v7_close(fd);
    }

    if (viewer_img_w == 0) {
        mw_draw_text(wid, mw_gc, VIEWER_CANVAS_X + 24, VIEWER_CANVAS_Y + 40,
                     "No image loaded (supports PPM P6/P3 & 24-bit BMP).", th->muted);
    }

    (void)snprintf(info, sizeof(info), "%s  %dx%d", viewer_fmt, viewer_img_w, viewer_img_h);
    mw_draw_text_right(wid, mw_gc, VIEWER_W - 10, 10, info, th->accent);

    mw_fill_rect(wid, mw_gc, 0, VIEWER_H - 22, VIEWER_W, 22, th->panel_hi);
    mw_draw_text_limited(wid, mw_gc, 10, VIEWER_H - 19,
                         viewer_path[0] ? viewer_path : viewer_status, 72, th->panel_text);
    GrFlush();
}

static void viewer_step(int dir)
{
    mw_dir_entry ents[MW_FS_MAX_ENTRIES];
    int n = mw_fs_listdir(mw_fs_cwd(), ents, MW_FS_MAX_ENTRIES);
    int cur = -1;
    int i;

    for (i = 0; i < n; i++) {
        if (!ents[i].is_dir && is_img_file(ents[i].name)) {
            char full[MW_PATH_MAX];
            mw_fs_resolve(full, (int)sizeof(full), ents[i].name);
            if (strcmp(full, viewer_path) == 0) { cur = i; break; }
            if (cur < 0) cur = i;
        }
    }
    if (cur < 0) return;
    for (i = 1; i <= n; i++) {
        int idx = (cur + dir * i + n * 4) % n;
        if (!ents[idx].is_dir && is_img_file(ents[idx].name)) {
            mw_fs_resolve(viewer_path, (int)sizeof(viewer_path), ents[idx].name);
            break;
        }
    }
}

static void viewer_event(mw_app *app, GR_EVENT *event)
{
    if (event->type == GR_EVENT_TYPE_EXPOSURE && event->exposure.wid == app->wid) {
        viewer_draw(app);
    } else if (event->type == GR_EVENT_TYPE_BUTTON_DOWN && event->button.wid == app->wid) {
        int x = event->button.x;
        int y = event->button.y;

        GrSetFocus(app->wid);
        if (y >= 5 && y < 29) {
            if (x >= 8 && x < 66) viewer_step(-1);
            else if (x >= 72 && x < 130) viewer_step(1);
            else if (x >= 140 && x < 194) viewer_zoom_pct = 50;
            else if (x >= 200 && x < 258) viewer_zoom_pct = 100;
            else if (x >= 264 && x < 322) viewer_zoom_pct = 200;
            else if (x >= 328 && x < 382) viewer_zoom_pct = 0;
            viewer_draw(app);
        }
    }
}

static void viewer_open(mw_app *app)
{
    app->x = 240;
    app->y = 90;
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       VIEWER_W, VIEWER_H, MW_COLOR_WINDOW))
        return;
    viewer_draw(app);
}

void mw_viewer_open_path(const char *path)
{
    if (path != NULL && path[0] != '\0')
        mw_fs_resolve(viewer_path, (int)sizeof(viewer_path), path);
    mw_app_launch("viewer");
    if (viewer_app.open)
        viewer_draw(&viewer_app);
}

void mw_viewer_register(void)
{
    memset(&viewer_app, 0, sizeof(viewer_app));
    viewer_app.id = "viewer";
    viewer_app.title = "UViewer";
    viewer_app.subtitle = "PPM & BMP image viewer";
    viewer_app.open_window = viewer_open;
    viewer_app.draw = viewer_draw;
    viewer_app.event = viewer_event;
    mw_app_register(&viewer_app);
}
