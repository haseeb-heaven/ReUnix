/* ReUnix project code; not part of original Research Unix V7. */

#include "monitor.h"
#include "ude/ude_fb.h"

#include <stdio.h>

void umon_ui_draw_cpu(ude_framebuffer *fb, ude_rect area, const umon_context *ctx)
{
    char buf[96];
    int y = area.y + 8;
    int max_cores;

    if (fb == NULL || ctx == NULL) {
        return;
    }

    snprintf(buf, sizeof(buf), "Overall CPU: %u%%   (User %u%%  Sys %u%%  Idle %u%%)",
             (unsigned int)ctx->cpu.total_pct, (unsigned int)ctx->cpu.user_pct,
             (unsigned int)ctx->cpu.sys_pct, (unsigned int)ctx->cpu.idle_pct);
    ude_fb_draw_text(fb, area.x + 12, y, buf, (ude_color){239, 240, 241}, 1, area);
    y += 16;

    snprintf(buf, sizeof(buf), "%u%%", (unsigned int)ctx->cpu.total_pct);
    umon_ui_draw_bar(fb, ude_rect_make(area.x + 12, y, area.width - 24, 18),
                     ctx->cpu.total_pct, (ude_color){56, 182, 255}, buf);
    y += 26;

    snprintf(buf, sizeof(buf), "Load Avg: %u.%02u / %u.%02u / %u.%02u   Freq: %s",
             (unsigned int)(ctx->cpu.load_1m_x100 / 100U),
             (unsigned int)(ctx->cpu.load_1m_x100 % 100U),
             (unsigned int)(ctx->cpu.load_5m_x100 / 100U),
             (unsigned int)(ctx->cpu.load_5m_x100 % 100U),
             (unsigned int)(ctx->cpu.load_15m_x100 / 100U),
             (unsigned int)(ctx->cpu.load_15m_x100 % 100U),
             ctx->cpu.freq_available ? "Supported" : "N/A (not exposed)");
    ude_fb_draw_text(fb, area.x + 12, y, buf, (ude_color){152, 162, 174}, 1, area);
    y += 18;

    max_cores = ctx->cpu.core_count;
    if (max_cores > 4) {
        max_cores = 4;
    }
    for (int i = 0; i < max_cores; i++) {
        snprintf(buf, sizeof(buf), "CPU %d: %u%%", i, (unsigned int)ctx->cpu.core_pct[i]);
        umon_ui_draw_bar(fb, ude_rect_make(area.x + 12, y, area.width - 24, 15),
                         ctx->cpu.core_pct[i], (ude_color){52, 211, 153}, buf);
        y += 19;
    }

    if (area.y + area.height - y >= 60) {
        umon_ui_draw_graph(fb, ude_rect_make(area.x + 12, y + 4, area.width - 24,
                                             (area.y + area.height) - y - 12),
                           &ctx->cpu.history, 100U, (ude_color){56, 182, 255},
                           "CPU Utilization History", "%");
    }
}
