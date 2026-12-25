/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

/*
 * Nuklear overlay controller implementation.
 *
 * Uses a single Nuklear context for interactive overlay dialogs (lock screen,
 * quick settings, search, devices). Renders Nuklear's command list with ude_fb_*
 * calls so the existing framebuffer pipeline (fb.c, compositor.c) is reused for
 * drawing primitives, and sub-region clipping is handled by ude_fb_fill_rect_clipped.
 *
 * One shared nk_context owns all overlay widget state. Input focus is managed
 * explicitly: only the topmost open overlay receives UDE events.
 */

#ifndef NDEBUG
#define NDEBUG
#endif
#define NK_ASSERT(expr) ((void)(expr))
#define NK_IMPLEMENTATION

#include "nuklear.h"
#include "ude/ude_nuklear.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ude/ude_fb.h"
#include "ude/ude_font.h"

/* ----------------------------------------------------------------------
 * Global user font & bounded context memory — shared across host and V7.
 * ---------------------------------------------------------------------- */

static struct nk_user_font ude_nk_user_font;
static uint8_t ude_nk_pool[16 * 1024];

static float ude_nk_text_width_cb(nk_handle handle, float height, const char *text, int len)
{
    char buf[128];
    int copy_len;

    (void)handle;
    (void)height;
    if (text == NULL || len <= 0)
        return 0.0f;
    copy_len = len < (int)sizeof(buf) - 1 ? len : (int)sizeof(buf) - 1;
    memcpy(buf, text, (size_t)copy_len);
    buf[copy_len] = '\0';
    return (float)ude_font_text_width(buf, 1);
}

/* ----------------------------------------------------------------------
 * Command-list renderer — iterates Nuklear's draw commands and emits ude_fb_*
 * calls. Text is rendered with the existing bitmap font at scale 1 to stay
 * consistent with the rest of the desktop.
 *
 * Scissor commands update the active clip rect so subsequent draws are
 * clipped to the overlay region.
 * ---------------------------------------------------------------------- */

struct ude_nk_clip {
    int x, y, w, h;
    bool active;
};

static struct ude_nk_clip ude_nk_clip_state;

static void ude_nk_apply_clip(int x, int y, int w, int h)
{
    ude_nk_clip_state.x = x;
    ude_nk_clip_state.y = y;
    ude_nk_clip_state.w = w;
    ude_nk_clip_state.h = h;
    ude_nk_clip_state.active = true;
}

static ude_rect ude_nk_current_clip(void)
{
    ude_rect r;

    if (!ude_nk_clip_state.active) {
        r.x = 0;
        r.y = 0;
        r.width = 0;
        r.height = 0;
        return r;
    }
    r.x = ude_nk_clip_state.x;
    r.y = ude_nk_clip_state.y;
    r.width = ude_nk_clip_state.w;
    r.height = ude_nk_clip_state.h;
    return r;
}

static ude_color nk_color_to_ude(struct nk_color c)
{
    ude_color r;

    r.red = (uint8_t)c.r;
    r.green = (uint8_t)c.g;
    r.blue = (uint8_t)c.b;
    return r;
}

static void ude_nk_put_pixel_clipped(ude_framebuffer *fb, int x, int y, ude_rect clip, ude_color col)
{
    if (x >= clip.x && y >= clip.y && x < clip.x + clip.width && y < clip.y + clip.height) {
        ude_fb_put_pixel(fb, x, y, col);
    }
}

static void ude_nk_draw_line_clipped(ude_framebuffer *fb, int x0, int y0, int x1, int y1,
                                     int thickness, ude_rect clip, ude_color col)
{
    int dx = x1 > x0 ? (x1 - x0) : (x0 - x1);
    int sx = x0 < x1 ? 1 : -1;
    int dy = -(y1 > y0 ? (y1 - y0) : (y0 - y1));
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    int thick = thickness > 1 ? thickness : 1;

    for (;;) {
        ude_fb_fill_rect_clipped(fb, ude_rect_make(x0, y0, thick, thick), clip, col);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        {
            int e2 = 2 * err;
            if (e2 >= dy) {
                err += dy;
                x0 += sx;
            }
            if (e2 <= dx) {
                err += dx;
                y0 += sy;
            }
        }
    }
}

static void ude_nk_fill_ellipse_clipped(ude_framebuffer *fb, int x, int y, int w, int h,
                                        ude_rect clip, ude_color col)
{
    int rx = w / 2;
    int ry = h / 2;
    int cx = x + rx;
    int cy = y + ry;
    long rx2 = (long)rx * (long)rx;
    long ry2 = (long)ry * (long)ry;

    if (rx <= 0 || ry <= 0) {
        ude_fb_fill_rect_clipped(fb, ude_rect_make(x, y, w, h), clip, col);
        return;
    }
    for (int dy = -ry; dy <= ry; dy++) {
        long rhs = rx2 * (ry2 - (long)dy * (long)dy);
        int span = 0;
        while (span <= rx && (long)(span + 1) * (long)(span + 1) * ry2 <= rhs) {
            span++;
        }
        ude_fb_fill_rect_clipped(fb, ude_rect_make(cx - span, cy + dy, span * 2 + 1, 1), clip, col);
    }
}

static void ude_nk_stroke_ellipse_clipped(ude_framebuffer *fb, int x, int y, int w, int h,
                                          int thickness, ude_rect clip, ude_color col)
{
    int rx = w / 2;
    int ry = h / 2;
    int cx = x + rx;
    int cy = y + ry;
    long rx2 = (long)rx * (long)rx;
    long ry2 = (long)ry * (long)ry;
    int thick = thickness > 1 ? thickness : 1;

    if (rx <= 0 || ry <= 0) {
        return;
    }
    for (int dy = -ry; dy <= ry; dy++) {
        long rhs = rx2 * (ry2 - (long)dy * (long)dy);
        int span = 0;
        while (span <= rx && (long)(span + 1) * (long)(span + 1) * ry2 <= rhs) {
            span++;
        }
        ude_fb_fill_rect_clipped(fb, ude_rect_make(cx - span, cy + dy, thick, thick), clip, col);
        ude_fb_fill_rect_clipped(fb, ude_rect_make(cx + span, cy + dy, thick, thick), clip, col);
    }
}

static void ude_nk_fill_polygon_clipped(ude_framebuffer *fb, const struct nk_vec2i *pts, int count,
                                        ude_rect clip, ude_color col)
{
    int min_y;
    int max_y;
    int nodes[32];

    if (pts == NULL || count < 3) {
        return;
    }
    min_y = pts[0].y;
    max_y = pts[0].y;
    for (int i = 1; i < count; i++) {
        if (pts[i].y < min_y) min_y = pts[i].y;
        if (pts[i].y > max_y) max_y = pts[i].y;
    }
    if (min_y < clip.y) min_y = clip.y;
    if (max_y >= clip.y + clip.height) max_y = clip.y + clip.height - 1;

    for (int py = min_y; py <= max_y; py++) {
        int n = 0;
        int j = count - 1;
        for (int i = 0; i < count && n < 32; i++) {
            int yi = pts[i].y;
            int yj = pts[j].y;
            if ((yi < py && yj >= py) || (yj < py && yi >= py)) {
                nodes[n++] = pts[i].x + ((py - yi) * (pts[j].x - pts[i].x)) / (yj - yi);
            }
            j = i;
        }
        for (int i = 0; i < n - 1; i++) {
            for (int k = i + 1; k < n; k++) {
                if (nodes[k] < nodes[i]) {
                    int tmp = nodes[i];
                    nodes[i] = nodes[k];
                    nodes[k] = tmp;
                }
            }
        }
        for (int i = 0; i + 1 < n; i += 2) {
            if (nodes[i + 1] >= nodes[i]) {
                ude_fb_fill_rect_clipped(fb,
                                         ude_rect_make(nodes[i], py, nodes[i + 1] - nodes[i] + 1, 1),
                                         clip, col);
            }
        }
    }
}

/* 16-entry quarter-circle fixed-point sine LUT (scaled by 1024) to avoid libm on V7. */
static int ude_nk_isin(int deg)
{
    static const int qsin[19] = {
        0, 89, 178, 265, 350, 433, 512, 587, 658, 724,
        784, 839, 887, 928, 962, 989, 1008, 1020, 1024
    };
    int d = deg % 360;
    if (d < 0) d += 360;
    if (d <= 90) return qsin[d / 5];
    if (d <= 180) return qsin[(180 - d) / 5];
    if (d <= 270) return -qsin[(d - 180) / 5];
    return -qsin[(360 - d) / 5];
}

static int ude_nk_icos(int deg)
{
    return ude_nk_isin(deg + 90);
}

static void ude_nk_render_commands(ude_nuklear *nk, ude_rect region)
{
    const struct nk_command *cmd;

    ude_nk_clip_state.active = false;

    /*
     * Set the initial scissor to the overlay region so all Nuklear draws are
     * clipped to it. Nuklear's own NK_COMMAND_SCISSOR commands will update
     * this as widgets render.
     */
    ude_nk_apply_clip((int)region.x, (int)region.y,
                      (int)region.width, (int)region.height);

    nk_foreach(cmd, nk->ctx) {
        switch (cmd->type) {
        case NK_COMMAND_NOP:
            break;

        case NK_COMMAND_SCISSOR: {
            const struct nk_command_scissor *s =
                (const struct nk_command_scissor *)cmd;
            int sx = (int)s->x;
            int sy = (int)s->y;
            int sw = (int)s->w;
            int sh = (int)s->h;

            /*
             * Clamp to the overlay region so Nuklear can't draw outside the
             * dialog bounds even if its internal scissor computation is wider.
             */
            if (sx < region.x)
                sx = (int)region.x;
            if (sy < region.y)
                sy = (int)region.y;
            if (sx + sw > region.x + region.width)
                sw = (int)region.width - (sx - (int)region.x);
            if (sy + sh > region.y + region.height)
                sh = (int)region.height - (sy - (int)region.y);
            if (sw > 0 && sh > 0)
                ude_nk_apply_clip(sx, sy, sw, sh);
            break;
        }

        case NK_COMMAND_LINE: {
            const struct nk_command_line *l =
                (const struct nk_command_line *)cmd;
            ude_nk_draw_line_clipped(nk->framebuffer, (int)l->begin.x, (int)l->begin.y,
                                     (int)l->end.x, (int)l->end.y, (int)l->line_thickness,
                                     ude_nk_current_clip(), nk_color_to_ude(l->color));
            break;
        }

        case NK_COMMAND_RECT_FILLED: {
            const struct nk_command_rect_filled *r =
                (const struct nk_command_rect_filled *)cmd;
            ude_color col = nk_color_to_ude(r->color);
            ude_rect fill = ude_rect_make((int)r->x, (int)r->y,
                                           (int)r->w, (int)r->h);
            ude_fb_fill_rect_clipped(nk->framebuffer, fill,
                                      ude_nk_current_clip(), col);
            break;
        }

        case NK_COMMAND_RECT: {
            const struct nk_command_rect *r =
                (const struct nk_command_rect *)cmd;
            ude_color col = nk_color_to_ude(r->color);
            ude_rect clip = ude_nk_current_clip();
            int t = r->line_thickness > 0 ? (int)r->line_thickness : 1;
            int rx = (int)r->x;
            int ry = (int)r->y;
            int rw = (int)r->w;
            int rh = (int)r->h;
            ude_fb_fill_rect_clipped(nk->framebuffer, ude_rect_make(rx, ry, rw, t), clip, col);
            ude_fb_fill_rect_clipped(nk->framebuffer, ude_rect_make(rx, ry + rh - t, rw, t), clip, col);
            ude_fb_fill_rect_clipped(nk->framebuffer, ude_rect_make(rx, ry, t, rh), clip, col);
            ude_fb_fill_rect_clipped(nk->framebuffer, ude_rect_make(rx + rw - t, ry, t, rh), clip, col);
            break;
        }

        case NK_COMMAND_TEXT: {
            const struct nk_command_text *t =
                (const struct nk_command_text *)cmd;
            /* Use scale 1 to match the desktop's normal text size. */
            ude_fb_draw_text(nk->framebuffer, (int)t->x, (int)t->y,
                             t->string, nk_color_to_ude(t->foreground),
                             1, ude_nk_current_clip());
            break;
        }

        case NK_COMMAND_CIRCLE_FILLED: {
            const struct nk_command_circle_filled *c =
                (const struct nk_command_circle_filled *)cmd;
            ude_nk_fill_ellipse_clipped(nk->framebuffer, (int)c->x, (int)c->y,
                                        (int)c->w, (int)c->h, ude_nk_current_clip(),
                                        nk_color_to_ude(c->color));
            break;
        }

        case NK_COMMAND_CIRCLE: {
            const struct nk_command_circle *c =
                (const struct nk_command_circle *)cmd;
            ude_nk_stroke_ellipse_clipped(nk->framebuffer, (int)c->x, (int)c->y,
                                          (int)c->w, (int)c->h, (int)c->line_thickness,
                                          ude_nk_current_clip(), nk_color_to_ude(c->color));
            break;
        }

        case NK_COMMAND_TRIANGLE_FILLED: {
            const struct nk_command_triangle_filled *tr =
                (const struct nk_command_triangle_filled *)cmd;
            struct nk_vec2i pts[3] = {tr->a, tr->b, tr->c};
            ude_nk_fill_polygon_clipped(nk->framebuffer, pts, 3, ude_nk_current_clip(),
                                        nk_color_to_ude(tr->color));
            break;
        }

        case NK_COMMAND_TRIANGLE: {
            const struct nk_command_triangle *tr =
                (const struct nk_command_triangle *)cmd;
            ude_color col = nk_color_to_ude(tr->color);
            ude_rect clip = ude_nk_current_clip();
            int t = (int)tr->line_thickness;
            ude_nk_draw_line_clipped(nk->framebuffer, tr->a.x, tr->a.y, tr->b.x, tr->b.y, t, clip, col);
            ude_nk_draw_line_clipped(nk->framebuffer, tr->b.x, tr->b.y, tr->c.x, tr->c.y, t, clip, col);
            ude_nk_draw_line_clipped(nk->framebuffer, tr->c.x, tr->c.y, tr->a.x, tr->a.y, t, clip, col);
            break;
        }

        case NK_COMMAND_POLYGON_FILLED: {
            const struct nk_command_polygon_filled *pg =
                (const struct nk_command_polygon_filled *)cmd;
            ude_nk_fill_polygon_clipped(nk->framebuffer, pg->points, (int)pg->point_count,
                                        ude_nk_current_clip(), nk_color_to_ude(pg->color));
            break;
        }

        case NK_COMMAND_POLYGON: {
            const struct nk_command_polygon *pg =
                (const struct nk_command_polygon *)cmd;
            ude_color col = nk_color_to_ude(pg->color);
            ude_rect clip = ude_nk_current_clip();
            for (unsigned short i = 0; i < pg->point_count; i++) {
                unsigned short next = (unsigned short)((i + 1U) % pg->point_count);
                ude_nk_draw_line_clipped(nk->framebuffer, pg->points[i].x, pg->points[i].y,
                                         pg->points[next].x, pg->points[next].y,
                                         (int)pg->line_thickness, clip, col);
            }
            break;
        }

        case NK_COMMAND_POLYLINE: {
            const struct nk_command_polyline *pl =
                (const struct nk_command_polyline *)cmd;
            ude_color col = nk_color_to_ude(pl->color);
            ude_rect clip = ude_nk_current_clip();
            for (unsigned short i = 0; i + 1U < pl->point_count; i++) {
                ude_nk_draw_line_clipped(nk->framebuffer, pl->points[i].x, pl->points[i].y,
                                         pl->points[i + 1U].x, pl->points[i + 1U].y,
                                         (int)pl->line_thickness, clip, col);
            }
            break;
        }

        case NK_COMMAND_CURVE: {
            const struct nk_command_curve *cv =
                (const struct nk_command_curve *)cmd;
            ude_nk_draw_line_clipped(nk->framebuffer, cv->begin.x, cv->begin.y,
                                     cv->end.x, cv->end.y, (int)cv->line_thickness,
                                     ude_nk_current_clip(), nk_color_to_ude(cv->color));
            break;
        }

        case NK_COMMAND_RECT_MULTI_COLOR: {
            const struct nk_command_rect_multi_color *mc =
                (const struct nk_command_rect_multi_color *)cmd;
            ude_rect clip = ude_nk_current_clip();
            int x0 = (int)mc->x;
            int y0 = (int)mc->y;
            int w = (int)mc->w > 0 ? (int)mc->w : 1;
            int h = (int)mc->h > 0 ? (int)mc->h : 1;
            for (int py = 0; py < h; py++) {
                int y = y0 + py;
                if (y < clip.y || y >= clip.y + clip.height) continue;
                for (int px = 0; px < w; px++) {
                    int x = x0 + px;
                    if (x < clip.x || x >= clip.x + clip.width) continue;
                    int r_top = (mc->left.r * (w - px) + mc->right.r * px) / w;
                    int r_bot = (mc->bottom.r * (w - px) + mc->top.r * px) / w;
                    int g_top = (mc->left.g * (w - px) + mc->right.g * px) / w;
                    int g_bot = (mc->bottom.g * (w - px) + mc->top.g * px) / w;
                    int b_top = (mc->left.b * (w - px) + mc->right.b * px) / w;
                    int b_bot = (mc->bottom.b * (w - px) + mc->top.b * px) / w;
                    ude_color col = {
                        (uint8_t)((r_top * (h - py) + r_bot * py) / h),
                        (uint8_t)((g_top * (h - py) + g_bot * py) / h),
                        (uint8_t)((b_top * (h - py) + b_bot * py) / h)
                    };
                    ude_nk_put_pixel_clipped(nk->framebuffer, x, y, clip, col);
                }
            }
            break;
        }

        case NK_COMMAND_ARC:
        case NK_COMMAND_ARC_FILLED: {
            const struct nk_command_arc *a = (const struct nk_command_arc *)cmd;
            ude_color col = nk_color_to_ude(a->color);
            ude_rect clip = ude_nk_current_clip();
            int deg0 = (int)(a->a[0] * 57.29578f);
            int deg1 = (int)(a->a[1] * 57.29578f);
            int r = (int)a->r;
            int prev_x = (int)a->cx + (r * ude_nk_icos(deg0)) / 1024;
            int prev_y = (int)a->cy + (r * ude_nk_isin(deg0)) / 1024;
            if (deg1 < deg0) deg1 += 360;
            for (int d = deg0 + 10; d <= deg1; d += 10) {
                int nx = (int)a->cx + (r * ude_nk_icos(d)) / 1024;
                int ny = (int)a->cy + (r * ude_nk_isin(d)) / 1024;
                ude_nk_draw_line_clipped(nk->framebuffer, prev_x, prev_y, nx, ny,
                                         (int)a->line_thickness, clip, col);
                if (cmd->type == NK_COMMAND_ARC_FILLED) {
                    struct nk_vec2i tri[3];
                    tri[0].x = a->cx; tri[0].y = a->cy;
                    tri[1].x = (short)prev_x; tri[1].y = (short)prev_y;
                    tri[2].x = (short)nx; tri[2].y = (short)ny;
                    ude_nk_fill_polygon_clipped(nk->framebuffer, tri, 3, clip, col);
                }
                prev_x = nx;
                prev_y = ny;
            }
            break;
        }

        case NK_COMMAND_IMAGE: {
            const struct nk_command_image *im = (const struct nk_command_image *)cmd;
            ude_fb_fill_rect_clipped(nk->framebuffer,
                                     ude_rect_make((int)im->x, (int)im->y, (int)im->w, (int)im->h),
                                     ude_nk_current_clip(), nk_color_to_ude(im->col));
            break;
        }

        default:
            break;
        }
    }

    /*
     * Clear Nuklear's command list for the next frame. This must be called
     * after rendering so the next frame starts with an empty command buffer.
     */
    nk_clear(nk->ctx);
}

/* ----------------------------------------------------------------------
 * Context lifecycle
 * ---------------------------------------------------------------------- */

bool ude_nuklear_init(ude_nuklear *nk, ude_framebuffer *framebuffer,
                       void *font_memory, size_t font_memory_capacity)
{
    (void)font_memory;
    (void)font_memory_capacity;

    if (nk == NULL || framebuffer == NULL)
        return false;

    memset(nk, 0, sizeof(*nk));
    nk->framebuffer = framebuffer;
    nk->fb_width = framebuffer->width;
    nk->fb_height = framebuffer->height;

    ude_nk_user_font.userdata = nk_handle_ptr(NULL);
    ude_nk_user_font.height = (float)(ude_font_text_height(1) + 4);
    ude_nk_user_font.width = ude_nk_text_width_cb;

    nk->ctx = (nk_context *)calloc(1U, sizeof(struct nk_context));
    if (nk->ctx == NULL)
        return false;

    if (!nk_init_fixed(nk->ctx, ude_nk_pool, sizeof(ude_nk_pool), &ude_nk_user_font)) {
        free(nk->ctx);
        nk->ctx = NULL;
        return false;
    }
    nk_style_set_font(nk->ctx, &ude_nk_user_font);
    {
        struct nk_color table[NK_COLOR_COUNT];
        table[NK_COLOR_TEXT] = nk_rgba(239, 240, 241, 255);
        table[NK_COLOR_WINDOW] = nk_rgba(35, 38, 41, 255);
        table[NK_COLOR_HEADER] = nk_rgba(49, 54, 59, 255);
        table[NK_COLOR_BORDER] = nk_rgba(61, 174, 233, 255);
        table[NK_COLOR_BUTTON] = nk_rgba(49, 54, 59, 255);
        table[NK_COLOR_BUTTON_HOVER] = nk_rgba(61, 174, 233, 255);
        table[NK_COLOR_BUTTON_ACTIVE] = nk_rgba(41, 128, 185, 255);
        table[NK_COLOR_TOGGLE] = nk_rgba(49, 54, 59, 255);
        table[NK_COLOR_TOGGLE_HOVER] = nk_rgba(61, 174, 233, 255);
        table[NK_COLOR_TOGGLE_CURSOR] = nk_rgba(61, 174, 233, 255);
        table[NK_COLOR_SELECT] = nk_rgba(41, 128, 185, 255);
        table[NK_COLOR_SELECT_ACTIVE] = nk_rgba(61, 174, 233, 255);
        table[NK_COLOR_SLIDER] = nk_rgba(27, 30, 32, 255);
        table[NK_COLOR_SLIDER_CURSOR] = nk_rgba(61, 174, 233, 255);
        table[NK_COLOR_SLIDER_CURSOR_HOVER] = nk_rgba(93, 193, 240, 255);
        table[NK_COLOR_SLIDER_CURSOR_ACTIVE] = nk_rgba(41, 128, 185, 255);
        table[NK_COLOR_PROPERTY] = nk_rgba(27, 30, 32, 255);
        table[NK_COLOR_EDIT] = nk_rgba(27, 30, 32, 255);
        table[NK_COLOR_EDIT_CURSOR] = nk_rgba(61, 174, 233, 255);
        table[NK_COLOR_COMBO] = nk_rgba(35, 38, 41, 255);
        table[NK_COLOR_CHART] = nk_rgba(35, 38, 41, 255);
        table[NK_COLOR_CHART_COLOR] = nk_rgba(61, 174, 233, 255);
        table[NK_COLOR_CHART_COLOR_HIGHLIGHT] = nk_rgba(239, 240, 241, 255);
        table[NK_COLOR_SCROLLBAR] = nk_rgba(27, 30, 32, 255);
        table[NK_COLOR_SCROLLBAR_CURSOR] = nk_rgba(77, 85, 92, 255);
        table[NK_COLOR_SCROLLBAR_CURSOR_HOVER] = nk_rgba(61, 174, 233, 255);
        table[NK_COLOR_SCROLLBAR_CURSOR_ACTIVE] = nk_rgba(41, 128, 185, 255);
        table[NK_COLOR_TAB_HEADER] = nk_rgba(49, 54, 59, 255);
        nk_style_from_table(nk->ctx, table);
        nk->ctx->style.window.rounding = 4.0f;
        nk->ctx->style.button.rounding = 4.0f;
        nk->ctx->style.edit.rounding = 4.0f;
        nk->ctx->style.window.padding = nk_vec2(8.0f, 8.0f);
        nk->ctx->style.window.spacing = nk_vec2(6.0f, 6.0f);
    }

    return true;
}

void ude_nuklear_shutdown(ude_nuklear *nk)
{
    if (nk == NULL)
        return;

    if (nk->ctx != NULL) {
        nk_free(nk->ctx);
        free(nk->ctx);
        nk->ctx = NULL;
    }
    if (nk->font_fallback != NULL) {
        free(nk->font_fallback);
        nk->font_fallback = NULL;
    }
    ude_nk_clip_state.active = false;
}

/* ----------------------------------------------------------------------
 * Input translation — route UDE events into Nuklear's input state.
 * ---------------------------------------------------------------------- */

void ude_nk_key(struct nk_context *ctx, int keycode, int down, char character);

void ude_nuklear_push_event(ude_nuklear *nk, const ude_event *event)
{
    if (nk == NULL || nk->ctx == NULL || event == NULL)
        return;

    nk_input_begin(nk->ctx);

    switch (event->type) {
    case UDE_EVENT_MOUSE_MOVE:
        nk_input_motion(nk->ctx, event->data.mouse.x, event->data.mouse.y);
        break;

    case UDE_EVENT_MOUSE_DOWN: {
        enum nk_buttons btn = NK_BUTTON_LEFT;
        if (event->data.mouse.button == UDE_MOUSE_BUTTON_RIGHT)
            btn = NK_BUTTON_RIGHT;
        else if (event->data.mouse.button == UDE_MOUSE_BUTTON_MIDDLE)
            btn = NK_BUTTON_MIDDLE;
        nk_input_motion(nk->ctx, event->data.mouse.x, event->data.mouse.y);
        nk_input_button(nk->ctx, btn, event->data.mouse.x, event->data.mouse.y, 1);
        break;
    }

    case UDE_EVENT_MOUSE_UP: {
        enum nk_buttons btn = NK_BUTTON_LEFT;
        if (event->data.mouse.button == UDE_MOUSE_BUTTON_RIGHT)
            btn = NK_BUTTON_RIGHT;
        else if (event->data.mouse.button == UDE_MOUSE_BUTTON_MIDDLE)
            btn = NK_BUTTON_MIDDLE;
        nk_input_motion(nk->ctx, event->data.mouse.x, event->data.mouse.y);
        nk_input_button(nk->ctx, btn, event->data.mouse.x, event->data.mouse.y, 0);
        break;
    }

    case UDE_EVENT_MOUSE_WHEEL:
        nk_input_scroll(nk->ctx, nk_vec2(0.0f, (float)-event->data.mouse.wheel));
        break;

    case UDE_EVENT_KEY_DOWN:
        ude_nk_key(nk->ctx, event->data.key.keycode, 1,
                   event->data.key.character);
        break;

    case UDE_EVENT_KEY_UP:
        ude_nk_key(nk->ctx, event->data.key.keycode, 0,
                   event->data.key.character);
        break;

    case UDE_EVENT_NONE:
    case UDE_EVENT_WINDOW_CLOSE:
    case UDE_EVENT_QUIT:
    default:
        break;
    }

    nk_input_end(nk->ctx);
}

void ude_nk_key(struct nk_context *ctx, int keycode, int down, char character)
{
    switch (keycode) {
    case UDE_KEY_LEFT:
        nk_input_key(ctx, NK_KEY_LEFT, (nk_bool)down);
        break;
    case UDE_KEY_RIGHT:
        nk_input_key(ctx, NK_KEY_RIGHT, (nk_bool)down);
        break;
    case UDE_KEY_UP:
        nk_input_key(ctx, NK_KEY_UP, (nk_bool)down);
        break;
    case UDE_KEY_DOWN:
        nk_input_key(ctx, NK_KEY_DOWN, (nk_bool)down);
        break;
    case UDE_KEY_ENTER:
        nk_input_key(ctx, NK_KEY_ENTER, (nk_bool)down);
        break;
    case UDE_KEY_ESCAPE:
        nk_input_key(ctx, NK_KEY_TEXT_RESET_MODE, (nk_bool)down);
        break;
    case UDE_KEY_BACKSPACE:
        nk_input_key(ctx, NK_KEY_BACKSPACE, (nk_bool)down);
        break;
    case UDE_KEY_DELETE:
        nk_input_key(ctx, NK_KEY_DEL, (nk_bool)down);
        break;
    case UDE_KEY_TAB:
        nk_input_key(ctx, NK_KEY_TAB, (nk_bool)down);
        break;

    default:
        if (character != '\0' && down) {
            nk_input_char(ctx, character);
        }
        break;
    }
}

/* ----------------------------------------------------------------------
 * Render — iterate Nuklear's command list and emit ude_fb_* calls into
 * the given region.
 * ---------------------------------------------------------------------- */

void ude_nuklear_render(ude_nuklear *nk, ude_rect region)
{
    if (nk == NULL || nk->ctx == NULL)
        return;

    ude_nk_render_commands(nk, region);
}

/* ----------------------------------------------------------------------
 * Layout helpers — thin wrappers around Nuklear immediate-mode widgets.
 *
 * Call these between ude_nuklear_push_event (for the current frame's input)
 * and ude_nuklear_render. They update Nuklear's layout state and widget
 * state; the rendering happens in ude_nuklear_render via the command list.
 */

bool ude_nuklear_begin_panel(ude_nuklear *nk, const char *title, ude_rect region)
{
    struct nk_rect nk_region;

    if (nk == NULL || nk->ctx == NULL || title == NULL)
        return false;

    nk_region.x = (float)region.x;
    nk_region.y = (float)region.y;
    nk_region.w = (float)region.width;
    nk_region.h = (float)region.height;

    nk_window_set_bounds(nk->ctx, title, nk_region);
    nk_window_set_focus(nk->ctx, title);
    if (!nk_begin(nk->ctx, title, nk_region, NK_WINDOW_BORDER | NK_WINDOW_NO_SCROLLBAR)) {
        nk_end(nk->ctx);
        return false;
    }

    nk_layout_row_dynamic(nk->ctx, 26.0f, 1);
    return true;
}

void ude_nuklear_end_panel(ude_nuklear *nk)
{
    if (nk == NULL || nk->ctx == NULL)
        return;

    nk_end(nk->ctx);
}

bool ude_nuklear_check(ude_nuklear *nk, const char *label, bool *value)
{
    nk_bool nku_value;

    if (nk == NULL || nk->ctx == NULL || label == NULL || value == NULL)
        return false;

    nku_value = *value ? 1 : 0;
    if (nk_checkbox_label(nk->ctx, label, &nku_value)) {
        *value = nku_value ? true : false;
    }
    return nku_value;
}

bool ude_nuklear_button(ude_nuklear *nk, const char *label)
{
    if (nk == NULL || nk->ctx == NULL || label == NULL)
        return false;

    return nk_button_label(nk->ctx, label);
}

void ude_nuklear_input(ude_nuklear *nk, const char *label, char *buffer,
                        size_t capacity)
{
    int len;

    (void)label;

    if (nk == NULL || nk->ctx == NULL || buffer == NULL)
        return;

    len = (int)strlen(buffer);
    if ((size_t)len >= capacity)
        len = (int)(capacity - 1);
    nk_edit_string(nk->ctx, NK_EDIT_SIMPLE, buffer, &len, (int)capacity,
                   nk_filter_default);
    if (len < 0)
        len = 0;
    if ((size_t)len >= capacity)
        len = (int)(capacity - 1);
    buffer[len] = '\0';
}

void ude_nuklear_label(ude_nuklear *nk, const char *text)
{
    if (nk == NULL || nk->ctx == NULL || text == NULL)
        return;

    nk_label(nk->ctx, text, NK_TEXT_LEFT);
}

void ude_nuklear_separator(ude_nuklear *nk)
{
    if (nk == NULL || nk->ctx == NULL)
        return;

    nk_layout_row_dynamic(nk->ctx, 4.0f, 1);
    nk_spacing(nk->ctx, 1);
    nk_layout_row_dynamic(nk->ctx, 26.0f, 1);
}

void ude_nuklear_row(ude_nuklear *nk, float height, int columns)
{
    if (nk == NULL || nk->ctx == NULL || columns < 1)
        return;

    nk_layout_row_dynamic(nk->ctx, height, columns);
}

bool ude_nuklear_slider_int(ude_nuklear *nk, int min_val, int *value, int max_val, int step)
{
    if (nk == NULL || nk->ctx == NULL || value == NULL)
        return false;

    return nk_slider_int(nk->ctx, min_val, value, max_val, step) != 0;
}

void ude_nuklear_progress(ude_nuklear *nk, size_t *value, size_t max_val)
{
    nk_size v;
    if (nk == NULL || nk->ctx == NULL || value == NULL || max_val == 0U)
        return;

    v = (nk_size)*value;
    nk_progress(nk->ctx, &v, (nk_size)max_val, nk_false);
    *value = (size_t)v;
}
