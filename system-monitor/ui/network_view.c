/* ReUnix project code; not part of original Research Unix V7. */

#include "monitor.h"
#include "ude/ude_fb.h"

#include <stdio.h>

void umon_ui_draw_network(ude_framebuffer *fb, ude_rect area, const umon_context *ctx)
{
    char buf[96];
    int y = area.y + 8;

    if (fb == NULL || ctx == NULL) {
        return;
    }

    if (!ctx->network.available) {
        ude_fb_draw_text(fb, area.x + 12, y, "Network Telemetry: Unavailable",
                         (ude_color){251, 191, 36}, 1, area);
        y += 18;
        ude_fb_draw_text(fb, area.x + 12, y, ctx->network.status_note,
                         (ude_color){152, 162, 174}, 1, area);
        return;
    }

    snprintf(buf, sizeof(buf), "Throughput: RX %u KiB/s  |  TX %u KiB/s",
             (unsigned int)ctx->network.total_rx_kib_s,
             (unsigned int)ctx->network.total_tx_kib_s);
    ude_fb_draw_text(fb, area.x + 12, y, buf, (ude_color){239, 240, 241}, 1, area);
    y += 16;

    ude_fb_draw_text(fb, area.x + 12, y,
                     "IFACE     STATE  RX(KiB)   TX(KiB)   PKTS(RX/TX)    ERR/DROP",
                     (ude_color){56, 182, 255}, 1, area);
    y += 15;

    for (int i = 0; i < ctx->network.count && i < 6; i++) {
        const umon_net_iface *ifp = &ctx->network.ifaces[i];
        snprintf(buf, sizeof(buf), "%-9.9s %-5s  %-8u  %-8u  %6u/%-6u  %u/%u",
                 ifp->name, ifp->up ? "UP" : "DOWN",
                 (unsigned int)(ifp->rx_bytes >> 10),
                 (unsigned int)(ifp->tx_bytes >> 10),
                 (unsigned int)ifp->rx_packets, (unsigned int)ifp->tx_packets,
                 (unsigned int)(ifp->rx_errors + ifp->tx_errors),
                 (unsigned int)(ifp->rx_drops + ifp->tx_drops));
        ude_fb_draw_text(fb, area.x + 12, y, buf, (ude_color){239, 240, 241}, 1, area);
        y += 15;
    }

    if (area.y + area.height - y >= 60) {
        umon_ui_draw_graph(fb, ude_rect_make(area.x + 12, y + 4, area.width - 24,
                                             (area.y + area.height) - y - 10),
                           &ctx->network.history, 0U, (ude_color){52, 211, 153},
                           "Network Throughput", "KiB/s");
    }
}
