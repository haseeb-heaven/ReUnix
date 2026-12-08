/* ReUnix project code; not part of original Research Unix V7. */

#include "monitor.h"
#include "ude/ude_fb.h"

#include <stdio.h>

void umon_ui_draw_memory(ude_framebuffer *fb, ude_rect area, const umon_context *ctx)
{
    char buf[96];
    int y = area.y + 8;

    if (fb == NULL || ctx == NULL) {
        return;
    }
    if (!ctx->memory.available) {
        ude_fb_draw_text(fb, area.x + 12, y, "Memory telemetry unavailable",
                         (ude_color){248, 113, 113}, 1, area);
        return;
    }

    {
        uint32_t u_mib_i = ctx->memory.used_kib / 1024U;
        uint32_t u_mib_f = ((ctx->memory.used_kib % 1024U) * 100U) / 1024U;
        uint32_t t_mib_i = ctx->memory.total_kib / 1024U;
        uint32_t f_mib_i = ctx->memory.free_kib / 1024U;
        uint32_t f_mib_f = ((ctx->memory.free_kib % 1024U) * 100U) / 1024U;
        snprintf(buf, sizeof(buf), "RAM: %u MiB total | %u.%02u MiB used (%u KiB) | %u.%02u MiB free",
                 (unsigned int)t_mib_i, (unsigned int)u_mib_i, (unsigned int)u_mib_f,
                 (unsigned int)ctx->memory.used_kib,
                 (unsigned int)f_mib_i, (unsigned int)f_mib_f);
        ude_fb_draw_text(fb, area.x + 12, y, buf, (ude_color){239, 240, 241}, 1, area);
        y += 16;

        snprintf(buf, sizeof(buf), "%u.%02u / %u MiB (%u%%)",
                 (unsigned int)u_mib_i, (unsigned int)u_mib_f,
                 (unsigned int)t_mib_i, (unsigned int)ctx->memory.used_pct);
        umon_ui_draw_bar(fb, ude_rect_make(area.x + 12, y, area.width - 24, 18),
                         ctx->memory.used_pct, (ude_color){167, 139, 250}, buf);
        y += 26;
    }

    snprintf(buf, sizeof(buf), "Available: %u MiB   Pages: %u used / %u free (%u B/pg)",
             (unsigned int)(ctx->memory.available_kib / 1024U),
             (unsigned int)ctx->memory.used_pages,
             (unsigned int)ctx->memory.free_pages,
             (unsigned int)ctx->memory.page_size);
    ude_fb_draw_text(fb, area.x + 12, y, buf, (ude_color){152, 162, 174}, 1, area);
    y += 16;

    if (ctx->memory.kernel_mem_available) {
        snprintf(buf, sizeof(buf), "Kernel/Reserved: %u KiB", (unsigned int)ctx->memory.kernel_kib);
    } else {
        snprintf(buf, sizeof(buf), "Kernel/Reserved: N/A");
    }
    ude_fb_draw_text(fb, area.x + 12, y, buf, (ude_color){152, 162, 174}, 1, area);
    y += 16;

    if (ctx->memory.swap_available) {
        uint16_t spct = ctx->memory.swap_total_kib > 0U
                            ? (uint16_t)((ctx->memory.swap_used_kib * 100U) /
                                         ctx->memory.swap_total_kib)
                            : 0U;
        snprintf(buf, sizeof(buf), "Swap: %u / %u KiB (%u%%)",
                 (unsigned int)ctx->memory.swap_used_kib,
                 (unsigned int)ctx->memory.swap_total_kib,
                 (unsigned int)spct);
        umon_ui_draw_bar(fb, ude_rect_make(area.x + 12, y, area.width - 24, 16),
                         spct, (ude_color){251, 191, 36}, buf);
        y += 22;
    } else {
        ude_fb_draw_text(fb, area.x + 12, y, "Swap: Not configured / unsupported",
                         (ude_color){152, 162, 174}, 1, area);
        y += 18;
    }

    if (area.y + area.height - y >= 60) {
        umon_ui_draw_graph(fb, ude_rect_make(area.x + 12, y + 4, area.width - 24,
                                             (area.y + area.height) - y - 12),
                           &ctx->memory.history, 100U, (ude_color){167, 139, 250},
                           "Memory Usage History", "%");
    }
}
