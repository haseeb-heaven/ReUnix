/* ReUnix project code; not part of original Research Unix V7 or AT&T System V sources. */
/* rd_gfx.c - 8-bit PseudoColor canvas, SDF shapes, FreeType Type1 text, X11 blit. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "rd.h"

static int clampi(int v, int lo, int hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static void px_blend(Canvas *c, int x, int y, rd_color col, int alpha)
{
    unsigned char *p;
    int inv;
    if (x < 0 || y < 0 || x >= c->w || y >= c->h || alpha <= 0) return;
    p = c->rgb + (y * c->w + x) * 3;
    if (alpha >= 255) {
        p[0] = (unsigned char)RD_R(col);
        p[1] = (unsigned char)RD_G(col);
        p[2] = (unsigned char)RD_B(col);
        return;
    }
    inv = 255 - alpha;
    p[0] = (unsigned char)((RD_R(col) * alpha + p[0] * inv) / 255);
    p[1] = (unsigned char)((RD_G(col) * alpha + p[1] * inv) / 255);
    p[2] = (unsigned char)((RD_B(col) * alpha + p[2] * inv) / 255);
}

static float sdf_round(float px, float py, float x, float y, float w, float h, float r)
{
    float hw = w * 0.5f;
    float hh = h * 0.5f;
    float qx = px - (x + hw);
    float qy = py - (y + hh);
    float ax;
    float ay;
    float m;
    float d;
    if (r > hw) r = hw;
    if (r > hh) r = hh;
    if (qx < 0) qx = -qx;
    if (qy < 0) qy = -qy;
    qx -= (hw - r);
    qy -= (hh - r);
    ax = qx > 0 ? qx : 0;
    ay = qy > 0 ? qy : 0;
    m = qx > qy ? qx : qy;
    d = (float)sqrt((double)(ax * ax + ay * ay));
    return d + (m < 0 ? m : 0) - r;
}

static int cov_from_sdf(float d)
{
    float c = 0.5f - d;
    if (c <= 0) return 0;
    if (c >= 1) return 255;
    return (int)(c * 255.0f + 0.5f);
}

void cv_init(Canvas *c, int w, int h)
{
    c->w = w;
    c->h = h;
    c->rgb = (unsigned char *)malloc((size_t)w * (size_t)h * 3);
    if (!c->rgb) { fprintf(stderr, "reunix-desktop: out of memory for canvas\n"); exit(1); }
    memset(c->rgb, 0, (size_t)w * (size_t)h * 3);
}

void cv_free(Canvas *c)
{
    if (c->rgb) free(c->rgb);
    c->rgb = 0;
    c->w = 0;
    c->h = 0;
}

void cv_resize(Canvas *c, int w, int h)
{
    unsigned char *p;
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    if (c->w == w && c->h == h) return;
    p = (unsigned char *)realloc(c->rgb, (size_t)w * (size_t)h * 3);
    if (!p) { fprintf(stderr, "reunix-desktop: out of memory for canvas\n"); exit(1); }
    c->rgb = p;
    c->w = w;
    c->h = h;
}

void cv_clear(Canvas *c, rd_color col)
{
    cv_fill_rect(c, 0, 0, c->w, c->h, col);
}

void cv_fill_rect(Canvas *c, int x, int y, int w, int h, rd_color col)
{
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w > c->w ? c->w : x + w;
    int y1 = y + h > c->h ? c->h : y + h;
    int iy;
    int ix;
    unsigned char r = (unsigned char)RD_R(col);
    unsigned char g = (unsigned char)RD_G(col);
    unsigned char b = (unsigned char)RD_B(col);
    for (iy = y0; iy < y1; iy++) { /* NOSONAR */
        unsigned char *p = c->rgb + (iy * c->w + x0) * 3;
        for (ix = x0; ix < x1; ix++) { /* NOSONAR */
            p[0] = r; p[1] = g; p[2] = b;
            p += 3;
        }
    }
}

void cv_fill_rect_alpha(Canvas *c, int x, int y, int w, int h, rd_color col, int alpha)
{
    int iy;
    int ix;
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w > c->w ? c->w : x + w;
    int y1 = y + h > c->h ? c->h : y + h;
    for (iy = y0; iy < y1; iy++) /* NOSONAR */
        for (ix = x0; ix < x1; ix++) /* NOSONAR */
            px_blend(c, ix, iy, col, alpha);
}

void cv_fill_rect_grad(Canvas *c, int x, int y, int w, int h, rd_color top, rd_color bot)
{
    int iy;
    int ix;
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w > c->w ? c->w : x + w;
    int y1 = y + h > c->h ? c->h : y + h;
    for (iy = y0; iy < y1; iy++) { /* NOSONAR */
        int t = h > 1 ? ((iy - y) * 255) / (h - 1) : 0;
        int r = RD_R(top) + ((RD_R(bot) - RD_R(top)) * t) / 255;
        int g = RD_G(top) + ((RD_G(bot) - RD_G(top)) * t) / 255;
        int b = RD_B(top) + ((RD_B(bot) - RD_B(top)) * t) / 255;
        unsigned char *p = c->rgb + (iy * c->w + x0) * 3;
        for (ix = x0; ix < x1; ix++) { /* NOSONAR */
            p[0] = (unsigned char)r; p[1] = (unsigned char)g; p[2] = (unsigned char)b;
            p += 3;
        }
    }
}

void cv_round_rect_alpha(Canvas *c, int x, int y, int w, int h, int r, rd_color col, int alpha) /* NOSONAR */
{
    int x0 = x - 1 < 0 ? 0 : x - 1;
    int y0 = y - 1 < 0 ? 0 : y - 1;
    int x1 = x + w + 1 > c->w ? c->w : x + w + 1;
    int y1 = y + h + 1 > c->h ? c->h : y + h + 1;
    int iy;
    int ix;
    if (w <= 0 || h <= 0) return;
    for (iy = y0; iy < y1; iy++) { /* NOSONAR */
        for (ix = x0; ix < x1; ix++) { /* NOSONAR */
            float d = sdf_round((float)ix + 0.5f, (float)iy + 0.5f,
                                (float)x, (float)y, (float)w, (float)h, (float)r);
            int cv = cov_from_sdf(d);
            if (cv > 0) px_blend(c, ix, iy, col, cv * alpha / 255);
        }
    }
}

void cv_round_rect(Canvas *c, int x, int y, int w, int h, int r, rd_color col)
{
    cv_round_rect_alpha(c, x, y, w, h, r, col, 255);
}

void cv_round_rect_grad(Canvas *c, int x, int y, int w, int h, int r, rd_color top, rd_color bot) /* NOSONAR */
{
    int x0 = x - 1 < 0 ? 0 : x - 1;
    int y0 = y - 1 < 0 ? 0 : y - 1;
    int x1 = x + w + 1 > c->w ? c->w : x + w + 1;
    int y1 = y + h + 1 > c->h ? c->h : y + h + 1;
    int iy;
    int ix;
    if (w <= 0 || h <= 0) return;
    for (iy = y0; iy < y1; iy++) { /* NOSONAR */
        int t = h > 1 ? clampi(((iy - y) * 255) / (h - 1), 0, 255) : 0;
        int rr = RD_R(top) + ((RD_R(bot) - RD_R(top)) * t) / 255;
        int gg = RD_G(top) + ((RD_G(bot) - RD_G(top)) * t) / 255;
        int bb = RD_B(top) + ((RD_B(bot) - RD_B(top)) * t) / 255;
        rd_color col = RD_RGB(rr, gg, bb);
        for (ix = x0; ix < x1; ix++) { /* NOSONAR */
            float d = sdf_round((float)ix + 0.5f, (float)iy + 0.5f,
                                (float)x, (float)y, (float)w, (float)h, (float)r);
            int cv = cov_from_sdf(d);
            if (cv > 0) px_blend(c, ix, iy, col, cv);
        }
    }
}

void cv_round_rect_border(Canvas *c, int x, int y, int w, int h, int r, rd_color col, int alpha, int thick) /* NOSONAR */
{
    int x0 = x - 2 < 0 ? 0 : x - 2;
    int y0 = y - 2 < 0 ? 0 : y - 2;
    int x1 = x + w + 2 > c->w ? c->w : x + w + 2;
    int y1 = y + h + 2 > c->h ? c->h : y + h + 2;
    int iy;
    int ix;
    if (thick < 1) thick = 1;
    for (iy = y0; iy < y1; iy++) { /* NOSONAR */
        for (ix = x0; ix < x1; ix++) { /* NOSONAR */
            float d = sdf_round((float)ix + 0.5f, (float)iy + 0.5f,
                                (float)x, (float)y, (float)w, (float)h, (float)r);
            int outer = cov_from_sdf(d);
            int inner = cov_from_sdf(d + (float)thick);
            int cv = outer - inner;
            if (cv > 0) px_blend(c, ix, iy, col, cv * alpha / 255);
        }
    }
}

void cv_shadow_round(Canvas *c, int x, int y, int w, int h, int r, int spread, int alpha) /* NOSONAR */
{
    int x0 = x - spread - 1 < 0 ? 0 : x - spread - 1;
    int y0 = y - spread - 1 < 0 ? 0 : y - spread - 1;
    int x1 = x + w + spread + 1 > c->w ? c->w : x + w + spread + 1;
    int y1 = y + h + spread + 1 > c->h ? c->h : y + h + spread + 1;
    int iy;
    int ix;
    for (iy = y0; iy < y1; iy++) { /* NOSONAR */
        for (ix = x0; ix < x1; ix++) { /* NOSONAR */
            float d = sdf_round((float)ix + 0.5f, (float)iy + 0.5f,
                                (float)x, (float)y, (float)w, (float)h, (float)r);
            float t;
            int a;
            if (d <= 0) a = alpha;
            else if (d >= spread) continue;
            else {
                t = 1.0f - d / (float)spread;
                a = (int)((float)alpha * t * t + 0.5f);
            }
            px_blend(c, ix, iy, RD_RGB(0, 0, 0), a);
        }
    }
}

void cv_circle_alpha(Canvas *c, int cx, int cy, int r, rd_color col, int alpha)
{
    int x0 = cx - r - 1 < 0 ? 0 : cx - r - 1;
    int y0 = cy - r - 1 < 0 ? 0 : cy - r - 1;
    int x1 = cx + r + 2 > c->w ? c->w : cx + r + 2;
    int y1 = cy + r + 2 > c->h ? c->h : cy + r + 2;
    int iy;
    int ix;
    for (iy = y0; iy < y1; iy++) { /* NOSONAR */
        float dy = (float)iy + 0.5f - (float)cy;
        for (ix = x0; ix < x1; ix++) { /* NOSONAR */
            float dx = (float)ix + 0.5f - (float)cx;
            float d = (float)sqrt((double)(dx * dx + dy * dy)) - (float)r;
            int cv = cov_from_sdf(d);
            if (cv > 0) px_blend(c, ix, iy, col, cv * alpha / 255);
        }
    }
}

void cv_circle(Canvas *c, int cx, int cy, int r, rd_color col)
{
    cv_circle_alpha(c, cx, cy, r, col, 255);
}

void cv_ring_alpha(Canvas *c, int cx, int cy, int r, int thick, rd_color col, int alpha)
{
    int x0 = cx - r - 2 < 0 ? 0 : cx - r - 2;
    int y0 = cy - r - 2 < 0 ? 0 : cy - r - 2;
    int x1 = cx + r + 3 > c->w ? c->w : cx + r + 3;
    int y1 = cy + r + 3 > c->h ? c->h : cy + r + 3;
    int iy;
    int ix;
    for (iy = y0; iy < y1; iy++) { /* NOSONAR */
        float dy = (float)iy + 0.5f - (float)cy;
        for (ix = x0; ix < x1; ix++) { /* NOSONAR */
            float dx = (float)ix + 0.5f - (float)cx;
            float dist = (float)sqrt((double)(dx * dx + dy * dy));
            float d = dist - (float)r;
            int outer = cov_from_sdf(d);
            int inner = cov_from_sdf(d + (float)thick);
            int cv = outer - inner;
            if (cv > 0) px_blend(c, ix, iy, col, cv * alpha / 255);
        }
    }
}

static float sdf_segment(float px, float py, float x0, float y0, float x1, float y1)
{
    float vx = x1 - x0;
    float vy = y1 - y0;
    float wx = px - x0;
    float wy = py - y0;
    float c1 = wx * vx + wy * vy;
    float c2 = vx * vx + vy * vy;
    float t = c2 > 0.0001f ? c1 / c2 : 0;
    float dx;
    float dy;
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    dx = px - (x0 + vx * t);
    dy = py - (y0 + vy * t);
    return (float)sqrt((double)(dx * dx + dy * dy));
}

void cv_line_alpha(Canvas *c, int x0, int y0, int x1, int y1, int thick, rd_color col, int alpha) /* NOSONAR */
{
    int minx = (x0 < x1 ? x0 : x1) - thick - 2;
    int miny = (y0 < y1 ? y0 : y1) - thick - 2;
    int maxx = (x0 > x1 ? x0 : x1) + thick + 2;
    int maxy = (y0 > y1 ? y0 : y1) + thick + 2;
    int iy;
    int ix;
    float hw = (float)thick * 0.5f;
    if (minx < 0) minx = 0;
    if (miny < 0) miny = 0;
    if (maxx > c->w) maxx = c->w;
    if (maxy > c->h) maxy = c->h;
    for (iy = miny; iy < maxy; iy++) { /* NOSONAR */
        for (ix = minx; ix < maxx; ix++) { /* NOSONAR */
            float d = sdf_segment((float)ix + 0.5f, (float)iy + 0.5f,
                                  (float)x0, (float)y0, (float)x1, (float)y1) - hw;
            int cv = cov_from_sdf(d);
            if (cv > 0) px_blend(c, ix, iy, col, cv * alpha / 255);
        }
    }
}

void cv_poly_line(Canvas *c, const int *pts, int npts, int thick, rd_color col, int alpha)
{
    int i;
    for (i = 0; i + 1 < npts; i++) /* NOSONAR */
        cv_line_alpha(c, pts[i * 2], pts[i * 2 + 1], pts[i * 2 + 2], pts[i * 2 + 3], thick, col, alpha);
}

static float sdf_tri(float px, float py, float ax, float ay, float bx, float by, float cx, float cy) /* NOSONAR */
{
    float d1;
    float d2;
    float d3;
    float e1 = (px - bx) * (ay - by) - (ax - bx) * (py - by);
    float e2 = (px - cx) * (by - cy) - (bx - cx) * (py - cy);
    float e3 = (px - ax) * (cy - ay) - (cx - ax) * (py - ay);
    int neg = (e1 < 0) || (e2 < 0) || (e3 < 0);
    int pos = (e1 > 0) || (e2 > 0) || (e3 > 0);
    if (!(neg && pos)) return -1.0f;
    d1 = sdf_segment(px, py, ax, ay, bx, by);
    d2 = sdf_segment(px, py, bx, by, cx, cy);
    d3 = sdf_segment(px, py, cx, cy, ax, ay);
    if (d1 < d2) return d1;
    return d2 < d3 ? d2 : d3;
}

static float min3f(float a, float b, float c)
{
    float m = a;
    if (b < m) m = b;
    if (c < m) m = c;
    return m;
}

static float max3f(float a, float b, float c)
{
    float m = a;
    if (b > m) m = b;
    if (c > m) m = c;
    return m;
}

static void tri_alpha(Canvas *c, float ax, float ay, float bx, float by, float cx, float cy, rd_color col, int alpha) /* NOSONAR */
{
    int x0 = (int)min3f(ax, bx, cx) - 1;
    int y0 = (int)min3f(ay, by, cy) - 1;
    int x1 = (int)max3f(ax, bx, cx) + 2;
    int y1 = (int)max3f(ay, by, cy) + 2;
    int iy;
    int ix;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > c->w) x1 = c->w;
    if (y1 > c->h) y1 = c->h;
    for (iy = y0; iy < y1; iy++) { /* NOSONAR */
        for (ix = x0; ix < x1; ix++) { /* NOSONAR */
            float d = sdf_tri((float)ix + 0.5f, (float)iy + 0.5f, ax, ay, bx, by, cx, cy);
            if (d < 0.5f) px_blend(c, ix, iy, col, alpha);
            else if (d < 1.0f) px_blend(c, ix, iy, col, (int)((1.0f - d) * 2.0f * alpha));
        }
    }
}

void cv_draw_icon(Canvas *c, int kind, int x, int y, int s)
{
    if (s <= 0) return;
    switch (kind) {
    case ICON_FOLDER:
    case ICON_FILES: {
        int x0 = x + s * 8 / 100;
        int y0 = y + s * 22 / 100;
        int w = s * 84 / 100;
        int h = s * 62 / 100;
        rd_color c1 = kind == ICON_FILES ? RD_RGB(96, 165, 250) : RD_RGB(251, 191, 36);
        rd_color c2 = kind == ICON_FILES ? RD_RGB(37, 99, 235) : RD_RGB(217, 119, 6);
        cv_round_rect_alpha(c, x + s * 10 / 100, y + s * 12 / 100, s * 34 / 100, s * 18 / 100, s * 8 / 100, RD_RGB(245, 158, 11), 255);
        cv_round_rect_grad(c, x0, y0, w, h, s * 10 / 100, c1, c2);
        cv_round_rect_alpha(c, x0 + w * 10 / 100, y0 + h * 16 / 100, w * 80 / 100, h * 16 / 100, s * 3 / 100, RD_RGB(255, 255, 255), 70);
        break;
    }
    case ICON_FILE: {
        int x0 = x + s * 22 / 100;
        int y0 = y + s * 10 / 100;
        int w = s * 56 / 100;
        int h = s * 80 / 100;
        cv_round_rect_grad(c, x0, y0, w, h, s * 8 / 100, RD_RGB(226, 232, 240), RD_RGB(148, 163, 184));
        cv_round_rect_alpha(c, x0 + w * 20 / 100, y0 + h * 26 / 100, w * 60 / 100, s * 5 / 100, s * 3 / 100, RD_RGB(59, 130, 246), 220);
        cv_round_rect_alpha(c, x0 + w * 20 / 100, y0 + h * 44 / 100, w * 48 / 100, s * 5 / 100, s * 3 / 100, RD_RGB(100, 116, 139), 200);
        cv_round_rect_alpha(c, x0 + w * 20 / 100, y0 + h * 62 / 100, w * 34 / 100, s * 5 / 100, s * 3 / 100, RD_RGB(100, 116, 139), 200);
        break;
    }
    case ICON_TERMINAL: {
        cv_round_rect_grad(c, x + s * 10 / 100, y + s * 12 / 100, s * 80 / 100, s * 76 / 100, s * 16 / 100, RD_RGB(45, 55, 72), RD_RGB(15, 23, 42));
        cv_round_rect_alpha(c, x + s * 10 / 100, y + s * 12 / 100, s * 80 / 100, s * 14 / 100, s * 6 / 100, RD_RGB(148, 163, 184), 60);
        cv_line_alpha(c, x + s * 28 / 100, y + s * 42 / 100, x + s * 40 / 100, y + s * 52 / 100, s * 6 / 100, RD_RGB(74, 222, 128), 255);
        cv_line_alpha(c, x + s * 40 / 100, y + s * 52 / 100, x + s * 28 / 100, y + s * 62 / 100, s * 6 / 100, RD_RGB(74, 222, 128), 255);
        cv_line_alpha(c, x + s * 48 / 100, y + s * 64 / 100, x + s * 70 / 100, y + s * 64 / 100, s * 6 / 100, RD_RGB(226, 232, 240), 220);
        break;
    }
    case ICON_EDITOR: {
        cv_round_rect_grad(c, x + s * 12 / 100, y + s * 12 / 100, s * 76 / 100, s * 76 / 100, s * 16 / 100, RD_RGB(129, 140, 248), RD_RGB(67, 56, 202));
        cv_round_rect_alpha(c, x + s * 28 / 100, y + s * 28 / 100, s * 46 / 100, s * 5 / 100, s * 3 / 100, RD_RGB(255, 255, 255), 235);
        cv_round_rect_alpha(c, x + s * 28 / 100, y + s * 42 / 100, s * 36 / 100, s * 5 / 100, s * 3 / 100, RD_RGB(255, 255, 255), 200);
        cv_round_rect_alpha(c, x + s * 28 / 100, y + s * 56 / 100, s * 42 / 100, s * 5 / 100, s * 3 / 100, RD_RGB(255, 255, 255), 200);
        cv_round_rect_alpha(c, x + s * 54 / 100, y + s * 68 / 100, s * 4 / 100, s * 14 / 100, s * 2 / 100, RD_RGB(255, 255, 255), 240);
        break;
    }
    case ICON_INFO: {
        cv_circle(c, x + s / 2, y + s / 2, s * 40 / 100, RD_RGB(59, 130, 246));
        cv_circle_alpha(c, x + s / 2, y + s * 30 / 100, s * 7 / 100, RD_RGB(255, 255, 255), 255);
        cv_round_rect_alpha(c, x + s * 46 / 100, y + s * 42 / 100, s * 8 / 100, s * 32 / 100, s * 4 / 100, RD_RGB(255, 255, 255), 255);
        break;
    }
    case ICON_MENU: {
        cv_round_rect_alpha(c, x + s * 16 / 100, y + s * 26 / 100, s * 68 / 100, s * 10 / 100, s * 5 / 100, RD_RGB(226, 232, 240), 255);
        cv_round_rect_alpha(c, x + s * 16 / 100, y + s * 45 / 100, s * 68 / 100, s * 10 / 100, s * 5 / 100, RD_RGB(226, 232, 240), 255);
        cv_round_rect_alpha(c, x + s * 16 / 100, y + s * 64 / 100, s * 44 / 100, s * 10 / 100, s * 5 / 100, RD_RGB(226, 232, 240), 255);
        break;
    }
    case ICON_HOME: {
        tri_alpha(c, (float)x + s * 0.5f, (float)y + s * 0.10f,
                  (float)x + s * 0.08f, (float)y + s * 0.48f,
                  (float)x + s * 0.92f, (float)y + s * 0.48f, RD_RGB(248, 113, 113), 255);
        cv_round_rect_grad(c, x + s * 18 / 100, y + s * 44 / 100, s * 64 / 100, s * 44 / 100, s * 8 / 100, RD_RGB(254, 202, 202), RD_RGB(248, 113, 113));
        cv_round_rect_alpha(c, x + s * 42 / 100, y + s * 62 / 100, s * 16 / 100, s * 26 / 100, s * 4 / 100, RD_RGB(127, 29, 29), 255);
        break;
    }
    case ICON_VI: {
        cv_round_rect_grad(c, x + s * 10 / 100, y + s * 12 / 100, s * 80 / 100, s * 76 / 100, s * 16 / 100, RD_RGB(52, 211, 153), RD_RGB(5, 150, 105));
        cv_line_alpha(c, x + s * 24 / 100, y + s * 34 / 100, x + s * 38 / 100, y + s * 66 / 100, s * 9 / 100, RD_RGB(255, 255, 255), 245);
        cv_line_alpha(c, x + s * 52 / 100, y + s * 36 / 100, x + s * 52 / 100, y + s * 64 / 100, s * 9 / 100, RD_RGB(255, 255, 255), 245);
        break;
    }
    case ICON_TRASH: {
        cv_round_rect_grad(c, x + s * 22 / 100, y + s * 26 / 100, s * 56 / 100, s * 60 / 100, s * 10 / 100, RD_RGB(148, 163, 184), RD_RGB(71, 85, 105));
        cv_round_rect_alpha(c, x + s * 16 / 100, y + s * 18 / 100, s * 68 / 100, s * 12 / 100, s * 6 / 100, RD_RGB(203, 213, 225), 255);
        cv_round_rect_alpha(c, x + s * 40 / 100, y + s * 10 / 100, s * 20 / 100, s * 10 / 100, s * 4 / 100, RD_RGB(203, 213, 225), 255);
        break;
    }
    case ICON_CALC: {
        int i;
        cv_round_rect_grad(c, x + s * 10 / 100, y + s * 12 / 100, s * 80 / 100, s * 76 / 100, s * 16 / 100, RD_RGB(148, 163, 184), RD_RGB(71, 85, 105));
        cv_round_rect_alpha(c, x + s * 20 / 100, y + s * 22 / 100, s * 60 / 100, s * 20 / 100, s * 4 / 100, RD_RGB(15, 23, 42), 255);
        for (i = 0; i < 3; i++) { /* NOSONAR */
            cv_round_rect_alpha(c, x + s * (20 + i * 22) / 100, y + s * 52 / 100, s * 16 / 100, s * 14 / 100, s * 3 / 100, RD_RGB(30, 64, 120), 255);
            cv_round_rect_alpha(c, x + s * (20 + i * 22) / 100, y + s * 72 / 100, s * 16 / 100, s * 12 / 100, s * 3 / 100, RD_RGB(30, 64, 120), 255);
        }
        break;
    }
    case ICON_CLOCK: {
        cv_circle(c, x + s / 2, y + s / 2, s * 42 / 100, RD_RGB(59, 130, 246));
        cv_circle_alpha(c, x + s / 2, y + s / 2, s * 32 / 100, RD_RGB(15, 23, 42), 255);
        cv_line_alpha(c, x + s / 2, y + s / 2, x + s / 2, y + s * 28 / 100, s * 6 / 100, RD_RGB(226, 232, 240), 245);
        cv_line_alpha(c, x + s / 2, y + s / 2, x + s * 66 / 100, y + s * 58 / 100, s * 6 / 100, RD_RGB(96, 165, 250), 245);
        cv_circle(c, x + s / 2, y + s / 2, s * 6 / 100, RD_RGB(96, 165, 250));
        break;
    }
    case ICON_PROC: {
        cv_round_rect_grad(c, x + s * 10 / 100, y + s * 14 / 100, s * 80 / 100, s * 72 / 100, s * 12 / 100, RD_RGB(30, 41, 59), RD_RGB(15, 23, 42));
        cv_round_rect_border(c, x + s * 10 / 100, y + s * 14 / 100, s * 80 / 100, s * 72 / 100, s * 12 / 100, RD_RGB(96, 165, 250), 200, 1);
        cv_line_alpha(c, x + s * 18 / 100, y + s * 66 / 100, x + s * 18 / 100, y + s * 48 / 100, s * 6 / 100, RD_RGB(46, 194, 126), 255);
        cv_line_alpha(c, x + s * 34 / 100, y + s * 66 / 100, x + s * 34 / 100, y + s * 34 / 100, s * 6 / 100, RD_RGB(96, 165, 250), 255);
        cv_line_alpha(c, x + s * 50 / 100, y + s * 66 / 100, x + s * 50 / 100, y + s * 44 / 100, s * 6 / 100, RD_RGB(254, 188, 46), 255);
        cv_line_alpha(c, x + s * 66 / 100, y + s * 66 / 100, x + s * 66 / 100, y + s * 28 / 100, s * 6 / 100, RD_RGB(255, 95, 87), 255);
        cv_line_alpha(c, x + s * 82 / 100, y + s * 66 / 100, x + s * 82 / 100, y + s * 52 / 100, s * 6 / 100, RD_RGB(148, 163, 184), 255);
        break;
    }
    case ICON_IMG: {
        cv_round_rect_grad(c, x + s * 10 / 100, y + s * 14 / 100, s * 80 / 100, s * 72 / 100, s * 12 / 100, RD_RGB(45, 55, 72), RD_RGB(15, 23, 42));
        cv_round_rect_border(c, x + s * 10 / 100, y + s * 14 / 100, s * 80 / 100, s * 72 / 100, s * 12 / 100, RD_RGB(96, 165, 250), 180, 1);
        cv_circle(c, x + s * 68 / 100, y + s * 36 / 100, s * 8 / 100, RD_RGB(254, 188, 46));
        tri_alpha(c, (float)x + s * 0.30f, (float)y + s * 0.70f, (float)x + s * 0.48f, (float)y + s * 0.42f,
                  (float)x + s * 0.66f, (float)y + s * 0.70f, RD_RGB(46, 194, 126), 255);
        tri_alpha(c, (float)x + s * 0.52f, (float)y + s * 0.70f, (float)x + s * 0.66f, (float)y + s * 0.52f,
                  (float)x + s * 0.80f, (float)y + s * 0.70f, RD_RGB(30, 144, 96), 255);
        break;
    }
    case ICON_DISK: {
        cv_round_rect_grad(c, x + s * 12 / 100, y + s * 20 / 100, s * 76 / 100, s * 60 / 100, s * 10 / 100, RD_RGB(148, 163, 184), RD_RGB(71, 85, 105));
        cv_circle(c, x + s * 50 / 100, y + s * 50 / 100, s * 20 / 100, RD_RGB(203, 213, 225));
        cv_circle(c, x + s * 50 / 100, y + s * 50 / 100, s * 7 / 100, RD_RGB(30, 41, 59));
        cv_round_rect_alpha(c, x + s * 16 / 100, y + s * 28 / 100, s * 16 / 100, s * 6 / 100, s * 3 / 100, RD_RGB(15, 23, 42), 200);
        break;
    }
    case ICON_SETTINGS: {
        cv_round_rect_grad(c, x + s * 14 / 100, y + s * 14 / 100, s * 72 / 100, s * 72 / 100, s * 18 / 100, RD_RGB(148, 163, 184), RD_RGB(71, 85, 105));
        cv_circle(c, x + s * 50 / 100, y + s * 50 / 100, s * 16 / 100, RD_RGB(15, 23, 42));
        cv_circle(c, x + s * 50 / 100, y + s * 50 / 100, s * 7 / 100, RD_RGB(203, 213, 225));
        break;
    }
    case ICON_PKG: {
        cv_round_rect_grad(c, x + s * 18 / 100, y + s * 24 / 100, s * 64 / 100, s * 56 / 100, s * 8 / 100, RD_RGB(251, 191, 36), RD_RGB(180, 83, 9));
        cv_round_rect_alpha(c, x + s * 18 / 100, y + s * 42 / 100, s * 64 / 100, s * 8 / 100, s * 2 / 100, RD_RGB(120, 53, 15), 220);
        cv_round_rect_alpha(c, x + s * 50 / 100, y + s * 24 / 100, s * 6 / 100, s * 56 / 100, s * 1 / 100, RD_RGB(120, 53, 15), 220);
        break;
    }
    case ICON_SHOT: {
        cv_round_rect_grad(c, x + s * 12 / 100, y + s * 26 / 100, s * 76 / 100, s * 54 / 100, s * 12 / 100, RD_RGB(96, 165, 250), RD_RGB(30, 64, 180));
        cv_circle(c, x + s * 50 / 100, y + s * 53 / 100, s * 17 / 100, RD_RGB(15, 23, 42));
        cv_circle(c, x + s * 50 / 100, y + s * 53 / 100, s * 9 / 100, RD_RGB(96, 165, 250));
        cv_round_rect_alpha(c, x + s * 34 / 100, y + s * 18 / 100, s * 32 / 100, s * 12 / 100, s * 4 / 100, RD_RGB(148, 163, 184), 255);
        break;
    }
    default: {
        cv_round_rect_grad(c, x + s * 12 / 100, y + s * 12 / 100, s * 76 / 100, s * 76 / 100, s * 18 / 100, RD_RGB(96, 165, 250), RD_RGB(37, 99, 235));
        cv_round_rect_alpha(c, x + s * 30 / 100, y + s * 30 / 100, s * 40 / 100, s * 40 / 100, s * 10 / 100, RD_RGB(255, 255, 255), 230);
        break;
    }
    }
}

static void add_pal(RApp *a, int r, int g, int b)
{
    XColor xc;
    if (a->npal >= RD_PAL_MAX) return;
    if (r < 0) r = 0;
    if (r > 255) r = 255;
    if (g < 0) g = 0;
    if (g > 255) g = 255;
    if (b < 0) b = 0;
    if (b > 255) b = 255;
    xc.red = (unsigned short)(r * 257);
    xc.green = (unsigned short)(g * 257);
    xc.blue = (unsigned short)(b * 257);
    xc.flags = DoRed | DoGreen | DoBlue;
    if (!XAllocColor(a->dpy, a->cmap, &xc)) {
        /* fall back to the closest already allocated entry */
        int i;
        int best = 0;
        long bd = 0x7fffffff;
        for (i = 0; i < a->npal; i++) { /* NOSONAR */
            long dr = a->pal_rgb[i][0] - r;
            long dg = a->pal_rgb[i][1] - g;
            long db = a->pal_rgb[i][2] - b;
            long d = dr * dr + dg * dg + db * db;
            if (d < bd) { bd = d; best = i; }
        }
        if (a->npal > 0) {
            a->pal_rgb[a->npal][0] = (unsigned char)r;
            a->pal_rgb[a->npal][1] = (unsigned char)g;
            a->pal_rgb[a->npal][2] = (unsigned char)b;
            a->pal_pix[a->npal] = a->pal_pix[best];
            a->npal++;
        }
        return;
    }
    a->pal_rgb[a->npal][0] = (unsigned char)r;
    a->pal_rgb[a->npal][1] = (unsigned char)g;
    a->pal_rgb[a->npal][2] = (unsigned char)b;
    a->pal_pix[a->npal] = xc.pixel;
    a->npal++;
}

static void palette_init(RApp *a)
{
    static const unsigned long accents[] = {
        0x3b82f6, 0x60a5fa, 0x93c5fd, 0x1d4ed8, 0x2563eb,
        0x0ea5e9, 0x38bdf8, 0x7dd3fc, 0x0369a1,
        0x6366f1, 0x818cf8, 0x4f46e5, 0x8b5cf6, 0xa78bfa, 0x7c3aed, 0xc4b5fd,
        0x22c55e, 0x4ade80, 0x16a34a, 0x14b8a6, 0x2dd4bf, 0x0d9488, 0x86efac,
        0xf59e0b, 0xfbbf24, 0xfcd34d, 0xea580c, 0xfb923c, 0xfdba74, 0xfde68a, 0xd97706,
        0xef4444, 0xf87171, 0xfca5a5, 0xdc2626, 0xec4899, 0xf472b6, 0xf9a8d4, 0xbe123c
    };
    int i;
    int r;
    int g;
    int b;
    a->npal = 0;
    a->cmap = DefaultColormap(a->dpy, a->screen);
    a->visual = DefaultVisual(a->dpy, a->screen);
    for (i = 0; i < 48; i++) { /* NOSONAR */
        int v = (i * 255) / 47;
        add_pal(a, v, v, v);
    }
    for (r = 0; r < 5; r++)
        for (g = 0; g < 5; g++)
            for (b = 0; b < 5; b++)
                add_pal(a, (r * 255) / 4, (g * 255) / 4, (b * 255) / 4);
    for (i = 0; i < (int)(sizeof(accents) / sizeof(accents[0])); i++) { /* NOSONAR */
        unsigned long c = accents[i];
        add_pal(a, (int)((c >> 16) & 255), (int)((c >> 8) & 255), (int)(c & 255));
    }
    for (i = 0; i < 32768; i++) { /* NOSONAR */
        int rr = ((i >> 10) & 31) * 8 + 4;
        int gg = ((i >> 5) & 31) * 8 + 4;
        int bb = (i & 31) * 8 + 4;
        long bestd = 0x7fffffff;
        int best = 0;
        int j;
        for (j = 0; j < a->npal; j++) { /* NOSONAR */
            long dr = a->pal_rgb[j][0] - rr;
            long dg = a->pal_rgb[j][1] - gg;
            long db = a->pal_rgb[j][2] - bb;
            long d = dr * dr + dg * dg + db * db;
            if (d < bestd) { bestd = d; best = j; }
        }
        a->lut[i] = (unsigned char)best;
    }
}

static int font_path(int idx, const char **path, int *px)
{
    static const char *dir = "/usr/X/lib/fonts/type1/";
    (void)dir;
    switch (idx) {
    case RD_FONT_UI:   *path = "/usr/X/lib/fonts/type1/HV______.pfa"; *px = 13; return 0;
    case RD_FONT_BOLD: *path = "/usr/X/lib/fonts/type1/HVB_____.pfa"; *px = 13; return 0;
    case RD_FONT_SMALL:*path = "/usr/X/lib/fonts/type1/HV______.pfa"; *px = 11; return 0;
    case RD_FONT_TITLE:*path = "/usr/X/lib/fonts/type1/HVB_____.pfa"; *px = 14; return 0;
    case RD_FONT_HEAD: *path = "/usr/X/lib/fonts/type1/HVB_____.pfa"; *px = 22; return 0;
    case RD_FONT_MONO: *path = "/usr/X/lib/fonts/type1/COM_____.pfa"; *px = 13; return 0;
    case RD_FONT_MONOB:*path = "/usr/X/lib/fonts/type1/COB_____.pfa"; *px = 13; return 0;
    default: return -1;
    }
}

int rd_fonts_init(RApp *a)
{
    int i;
    if (FT_Init_FreeType(&a->ft)) {
        fprintf(stderr, "reunix-desktop: FreeType init failed\n");
        return -1;
    }
    for (i = 0; i < RD_FONT_COUNT; i++) { /* NOSONAR */
        const char *path;
        int px;
        font_path(i, &path, &px);
        memset(&a->fonts[i], 0, sizeof(a->fonts[i]));
        if (FT_New_Face(a->ft, path, 0, &a->fonts[i].face)) {
            fprintf(stderr, "reunix-desktop: cannot load font %s\n", path);
            return -1;
        }
        FT_Set_Pixel_Sizes(a->fonts[i].face, 0, px);
        a->fonts[i].px = px;
        a->fonts[i].ascent = (int)(a->fonts[i].face->size->metrics.ascender >> 6);
        a->fonts[i].descent = -(int)(a->fonts[i].face->size->metrics.descender >> 6);
        a->fonts[i].height = (int)(a->fonts[i].face->size->metrics.height >> 6);
    }
    return 0;
}

static Glyph *get_glyph(RApp *a, int fi, unsigned char ch)
{
    RDFont *f = &a->fonts[fi];
    Glyph *g = &f->glyphs[ch];
    FT_GlyphSlot slot;
    int rows;
    int width;
    int pitch;
    int y;
    if (g->loaded) return g;
    g->loaded = 1;
    if (FT_Load_Char(f->face, ch, FT_LOAD_DEFAULT)) return g;
    slot = f->face->glyph;
    if (slot->format != FT_GLYPH_FORMAT_BITMAP && FT_Render_Glyph(slot, ft_render_mode_normal)) return g;
    g->w = slot->bitmap.width;
    g->h = slot->bitmap.rows;
    g->left = slot->bitmap_left;
    g->top = slot->bitmap_top;
    g->advance = (int)(slot->advance.x >> 6);
    width = g->w;
    rows = g->h;
    pitch = slot->bitmap.pitch;
    if (pitch < 0) pitch = -pitch;
    g->pitch = pitch;
    if (width > 0 && rows > 0) {
        g->bm = (unsigned char *)malloc((size_t)pitch * rows);
        if (!g->bm) return g;
        for (y = 0; y < rows; y++) /* NOSONAR */
            memcpy(g->bm + y * pitch, slot->bitmap.buffer + y * slot->bitmap.pitch, (size_t)width);
    }
    return g;
}

int rd_text_width_n(RApp *a, int fi, const char *s, int n)
{
    int i;
    int w = 0;
    for (i = 0; i < n && s[i]; i++) { /* NOSONAR */
        const Glyph *g = get_glyph(a, fi, (unsigned char)s[i]);
        w += g->advance;
    }
    return w;
}

int rd_text_width(RApp *a, int fi, const char *s)
{
    return rd_text_width_n(a, fi, s, (int)strlen(s));
}

int rd_text_height(const RApp *a, int fi)
{
    return a->fonts[fi].height;
}

int rd_text_ascent(const RApp *a, int fi)
{
    return a->fonts[fi].ascent;
}

void rd_text_draw_n(Canvas *c, RApp *a, int fi, int x, int baseline, const char *s, int n, rd_color col, int alpha) /* NOSONAR */
{
    int i;
    int pen = x;
    for (i = 0; i < n && s[i]; i++) { /* NOSONAR */
        const Glyph *g = get_glyph(a, fi, (unsigned char)s[i]);
        if (g->bm && g->w > 0 && g->h > 0) {
            int gx = pen + g->left;
            int gy = baseline - g->top;
            int yy;
            int xx;
            for (yy = 0; yy < g->h; yy++) { /* NOSONAR */
                const unsigned char *row = g->bm + yy * g->pitch;
                for (xx = 0; xx < g->w; xx++) { /* NOSONAR */
                    int cov = row[xx];
                    if (cov > 0) {
                        int aa = (cov * alpha) / 255;
                        if (aa > 0) px_blend(c, gx + xx, gy + yy, col, aa);
                    }
                }
            }
        }
        pen += g->advance;
    }
}

void rd_text_draw(Canvas *c, RApp *a, int fi, int x, int baseline, const char *s, rd_color col, int alpha) /* NOSONAR */
{
    rd_text_draw_n(c, a, fi, x, baseline, s, (int)strlen(s), col, alpha);
}

void rd_text_draw_center(Canvas *c, RApp *a, int fi, int cx, int baseline, const char *s, rd_color col, int alpha) /* NOSONAR */
{
    int w = rd_text_width(a, fi, s);
    rd_text_draw(c, a, fi, cx - w / 2, baseline, s, col, alpha);
}

static void blit_canvas(RApp *a, Window win, Canvas *c)
{
    static const int bayer[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    int w = c->w;
    int h = c->h;
    int x;
    int y;
    size_t need = (size_t)w * (size_t)h;
    XImage *img;
    unsigned char *out;
    if (need > (size_t)a->scratch_cap) {
        unsigned char *p = (unsigned char *)realloc(a->scratch, need);
        if (!p) return;
        a->scratch = p;
        a->scratch_cap = (int)need;
    }
    out = a->scratch;
    for (y = 0; y < h; y++) { /* NOSONAR */
        unsigned char *row = c->rgb + (size_t)y * (size_t)w * 3;
        unsigned char *dst = out + (size_t)y * (size_t)w;
        for (x = 0; x < w; x++) { /* NOSONAR */
            int d = (bayer[((y & 3) << 2) | (x & 3)] - 8) * 2;
            int r = row[x * 3] + d;
            int g = row[x * 3 + 1] + d;
            int b = row[x * 3 + 2] + d;
            int bin;
            if (r < 0) r = 0; else if (r > 255) r = 255;
            if (g < 0) g = 0; else if (g > 255) g = 255;
            if (b < 0) b = 0; else if (b > 255) b = 255;
            bin = ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3);
            dst[x] = (unsigned char)a->pal_pix[a->lut[bin]];
        }
    }
    img = XCreateImage(a->dpy, a->visual, (unsigned int)a->depth, ZPixmap, 0,
                       (char *)out, (unsigned int)w, (unsigned int)h, 8, w);
    if (!img) return;
    XPutImage(a->dpy, win, a->gc, img, 0, 0, 0, 0, (unsigned int)w, (unsigned int)h);
    img->data = 0;
    XDestroyImage(img);
    XFlush(a->dpy);
}

void rd_present(RApp *a, Window win, Canvas *c)
{
    blit_canvas(a, win, c);
}

int rd_init(RApp *a, const char *display_name)
{
    XGCValues gv;
    memset(a, 0, sizeof(*a));
    a->dpy = XOpenDisplay(display_name);
    if (!a->dpy) {
        fprintf(stderr, "reunix-desktop: cannot open display %s\n", display_name ? display_name : "(default)");
        return -1;
    }
    a->screen = DefaultScreen(a->dpy);
    a->root = RootWindow(a->dpy, a->screen);
    a->width = DisplayWidth(a->dpy, a->screen);
    a->height = DisplayHeight(a->dpy, a->screen);
    a->depth = DefaultDepth(a->dpy, a->screen);
    a->gc = XCreateGC(a->dpy, a->root, 0, &gv);
    palette_init(a);
    if (rd_fonts_init(a)) return -1;
    return 0;
}

void rd_done(RApp *a)
{
    int i;
    int j;
    for (i = 0; i < RD_FONT_COUNT; i++) { /* NOSONAR */
        if (a->fonts[i].face) {
            for (j = 0; j < 256; j++) /* NOSONAR */
                if (a->fonts[i].glyphs[j].bm) free(a->fonts[i].glyphs[j].bm); /* NOSONAR */
            FT_Done_Face(a->fonts[i].face);
        }
    }
    if (a->ft) FT_Done_FreeType(a->ft);
    if (a->scratch) free(a->scratch);
    if (a->dpy) {
        XFreeGC(a->dpy, a->gc);
        XCloseDisplay(a->dpy);
    }
}

static const char *rd_tz_string(char *tzbuf, int sz)
{
    const char *tz = getenv("TZ");
    FILE *fp;
    if (tz && tz[0]) return tz;
    fp = fopen("/etc/TZ", "r");
    if (!fp) return 0;
    if (fgets(tzbuf, sz, fp)) {
        size_t l = strlen(tzbuf);
        while (l > 0 && (tzbuf[l - 1] == '\n' || tzbuf[l - 1] == '\r' || tzbuf[l - 1] == ' ')) tzbuf[--l] = 0;
        fclose(fp);
        return tzbuf;
    }
    fclose(fp);
    return 0;
}

static long rd_tz_parse(const char *tz)
{
    int i = 0;
    int sign = 1;
    int hh = 0;
    int mm = 0;
    while (tz[i] && !(tz[i] >= '0' && tz[i] <= '9') && tz[i] != '+' && tz[i] != '-') i++;
    if (tz[i] == '+') { sign = -1; i++; }
    else if (tz[i] == '-') { sign = 1; i++; }
    if (!(tz[i] >= '0' && tz[i] <= '9')) return 0;
    while (tz[i] >= '0' && tz[i] <= '9') { hh = hh * 10 + (tz[i] - '0'); i++; }
    if (tz[i] == ':') {
        i++;
        while (tz[i] >= '0' && tz[i] <= '9') { mm = mm * 10 + (tz[i] - '0'); i++; }
    }
    return (long)sign * (long)(hh * 3600 + mm * 60);
}

static long rd_tz_east_secs(void)
{
    char tzbuf[64];
    const char *tz = rd_tz_string(tzbuf, (int)sizeof(tzbuf));
    if (!tz) return 0;
    return rd_tz_parse(tz);
}

static void rd_days_to_date(long days, int *yy, int *mm, int *dd)
{
    long z = days + 719468L;
    long era = (z >= 0 ? z : z - 146096L) / 146097L;
    long doe = z - era * 146097L;
    long yoe = (doe - doe / 1460L + doe / 36524L - doe / 146096L) / 365L;
    long y = yoe + era * 400L;
    long doy = doe - (365L * yoe + yoe / 4L - yoe / 100L);
    long mp = (5L * doy + 2L) / 153L;
    long d = doy - (153L * mp + 2L) / 5L + 1L;
    long m = mp < 10L ? mp + 3L : mp - 9L;
    if (m <= 2L) y++;
    *yy = (int)y;
    *mm = (int)m;
    *dd = (int)d;
}

static int rd_day_of_year(int y, int m, int d)
{
    static const int cum[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    int n = cum[m - 1] + d - 1;
    if (m > 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) n++;
    return n;
}

void rd_localtime(time_t t, struct tm *out)
{
    long secs = (long)t + rd_tz_east_secs();
    long days = secs / 86400L;
    long rem = secs % 86400L;
    int y = 0;
    int mo = 1;
    int d = 1;
    if (rem < 0) {
        rem += 86400L;
        days -= 1L;
    }
    memset(out, 0, sizeof(*out));
    rd_days_to_date(days, &y, &mo, &d);
    out->tm_hour = (int)(rem / 3600L);
    out->tm_min = (int)((rem % 3600L) / 60L);
    out->tm_sec = (int)(rem % 60L);
    out->tm_mday = d;
    out->tm_mon = mo - 1;
    out->tm_year = y - 1900;
    out->tm_wday = (int)((days + 4L) % 7L);
    if (out->tm_wday < 0) out->tm_wday += 7;
    out->tm_yday = rd_day_of_year(y, mo, d);
    out->tm_isdst = 0;
}
