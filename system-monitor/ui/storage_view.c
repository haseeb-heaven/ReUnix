/* ReUnix project code; not part of original Research Unix V7. */

#include "monitor.h"
#include "ude/ude_fb.h"

#include <stdio.h>

void umon_ui_draw_storage(ude_framebuffer *fb, ude_rect area, const umon_context *ctx)
{
    char buf[96];
    int y = area.y + 8;

    if (fb == NULL || ctx == NULL) {
        return;
    }

    ude_fb_draw_text(fb, area.x + 12, y,
                     "DEVICE      MOUNT     TYPE    USED / TOTAL (KiB)   USE%",
                     (ude_color){56, 182, 255}, 1, area);
    y += 16;

    for (int i = 0; i < ctx->storage.fs_count && i < 5; i++) {
        const umon_fs_info *fs = &ctx->storage.filesystems[i];
        snprintf(buf, sizeof(buf), "%-11.11s %-9.9s %-7.7s %7u / %-7u    %3u%% %s",
                 fs->device, fs->mount_point, fs->fs_type,
                 (unsigned int)fs->used_kib, (unsigned int)fs->total_kib,
                 (unsigned int)fs->used_pct, fs->readonly ? "RO" : "RW");
        ude_fb_draw_text(fb, area.x + 12, y, buf, (ude_color){239, 240, 241}, 1, area);
        y += 14;
        umon_ui_draw_bar(fb, ude_rect_make(area.x + 12, y, area.width - 24, 12),
                         fs->used_pct, (ude_color){251, 191, 36}, NULL);
        y += 18;
    }

    if (ctx->storage.io.io_available) {
        snprintf(buf, sizeof(buf), "Disk I/O: %u ops/s   %u KiB/s   Total transfers: %u",
                 (unsigned int)ctx->storage.io.ops_per_sec,
                 (unsigned int)ctx->storage.io.kib_per_sec,
                 (unsigned int)ctx->storage.io.total_reads_writes);
    } else {
        snprintf(buf, sizeof(buf), "Disk I/O counters: N/A on this backend (showing %% used)");
    }
    ude_fb_draw_text(fb, area.x + 12, y, buf, (ude_color){152, 162, 174}, 1, area);
    y += 18;

    if (area.y + area.height - y >= 60) {
        umon_ui_draw_graph(fb, ude_rect_make(area.x + 12, y, area.width - 24,
                                             (area.y + area.height) - y - 8),
                           &ctx->storage.io.history, 0U, (ude_color){251, 191, 36},
                           ctx->storage.io.io_available ? "Disk I/O Throughput" : "Root Usage",
                           ctx->storage.io.io_available ? "KiB/s" : "%");
    }
}
