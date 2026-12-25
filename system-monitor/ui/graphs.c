/* ReUnix project code; not part of original Research Unix V7. */

#include "monitor.h"
#include "ude/ude_fb.h"
#include "ude/ude_font.h"

#include <stdio.h>

static void draw_segment(ude_framebuffer *fb, int x0, int y0, int x1, int y1, ude_color color)
{
    int dx = x1 >= x0 ? (x1 - x0) : (x0 - x1);
    int dy = y1 >= y0 ? (y1 - y0) : (y0 - y1);
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = dx - dy;

    for (;;) {
        ude_fb_put_pixel(fb, x0, y0, color);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        {
            int e2 = 2 * err;
            if (e2 > -dy) {
                err -= dy;
                x0 += sx;
            }
            if (e2 < dx) {
                err += dx;
                y0 += sy;
            }
        }
    }
}

void umon_ui_draw_bar(ude_framebuffer *fb, ude_rect area, uint16_t pct,
                      ude_color fill_color, const char *label)
{
    uint16_t clamped = pct > 100U ? 100U : pct;
    int fill_w;

    if (fb == NULL || area.width < 8 || area.height < 8) {
        return;
    }
    ude_fb_fill_rect(fb, area, (ude_color){22, 26, 33});
    ude_fb_draw_outline(fb, area, 1, (ude_color){52, 59, 70});
    fill_w = ((area.width - 2) * (int)clamped) / 100;
    if (fill_w > 0) {
        ude_fb_fill_rect(fb, ude_rect_make(area.x + 1, area.y + 1, fill_w, area.height - 2),
                         fill_color);
    }
    if (label != NULL && label[0] != '\0') {
        int ty = area.y + (area.height - 8) / 2;
        ude_fb_draw_text(fb, area.x + 6, ty, label, (ude_color){239, 240, 241}, 1, area);
    }
}

void umon_ui_draw_graph(ude_framebuffer *fb, ude_rect area, const umon_ring_u16 *ring,
                        uint16_t max_scale, ude_color line_color, const char *title,
                        const char *unit)
{
    umon_ring_stats stats;
    uint16_t scale = max_scale;
    char hdr[64];
    char footer[64];
    ude_rect plot;
    int n;

    if (fb == NULL || ring == NULL || area.width < 40 || area.height < 40) {
        return;
    }

    ude_fb_fill_rect(fb, area, (ude_color){22, 26, 33});
    ude_fb_draw_outline(fb, area, 1, (ude_color){52, 59, 70});
    stats = umon_ring_compute_stats(ring);
    if (scale == 0U) {
        scale = stats.max > 10U ? stats.max : 10U;
    }

    snprintf(hdr, sizeof(hdr), "%s (%u %s)", title != NULL ? title : "History",
             (unsigned int)stats.current, unit != NULL ? unit : "");
    ude_fb_draw_text(fb, area.x + 8, area.y + 6, hdr, (ude_color){239, 240, 241}, 1, area);

    plot = ude_rect_make(area.x + 8, area.y + 20, area.width - 16, area.height - 38);
    if (plot.width < 10 || plot.height < 10) {
        return;
    }
    ude_fb_fill_rect(fb, plot, (ude_color){16, 20, 26});
    ude_fb_draw_hline(fb, plot.x, plot.y + plot.height / 2, plot.width, (ude_color){34, 40, 50});
    ude_fb_draw_outline(fb, plot, 1, (ude_color){42, 48, 58});

    n = ring->count;
    if (n > 0) {
        int slots = UMON_HISTORY_CAPACITY;
        int prev_x = -1;
        int prev_y = -1;
        for (int i = 0; i < n; i++) {
            uint16_t v = umon_ring_get(ring, i);
            int clamped = (int)(v > scale ? scale : v);
            int x = plot.x + 1 + ((i + (slots - n)) * (plot.width - 2)) / (slots > 1 ? slots - 1 : 1);
            int y = plot.y + plot.height - 2 - ((clamped * (plot.height - 4)) / (int)scale);
            int bar_h = (plot.y + plot.height - 1) - y;
            if (bar_h > 0) {
                ude_fb_fill_rect(fb, ude_rect_make(x, y, 2, bar_h),
                                 (ude_color){line_color.red / 3, line_color.green / 3,
                                             line_color.blue / 3});
            }
            if (prev_x >= 0) {
                draw_segment(fb, prev_x, prev_y, x, y, line_color);
            } else {
                ude_fb_put_pixel(fb, x, y, line_color);
            }
            prev_x = x;
            prev_y = y;
        }
    }

    snprintf(footer, sizeof(footer), "Min:%u Avg:%u Max:%u %s",
             (unsigned int)stats.min, (unsigned int)stats.avg, (unsigned int)stats.max,
             unit != NULL ? unit : "");
    ude_fb_draw_text(fb, area.x + 8, area.y + area.height - 13, footer,
                     (ude_color){152, 162, 174}, 1, area);
}
