/* ReUnix project code; not part of original Research Unix V7. */

#include "monitor.h"
#include "ude/ude_fb.h"
#include "ude/ude_platform.h"

#include <stdio.h>
#include <stdlib.h>

static umon_context *g_umon = NULL;

static const char *const tab_labels[UMON_TAB_COUNT] = {
    "Overview", "CPU", "Memory", "Processes", "Storage", "Network", "System"
};

static bool pt_in(int x, int y, ude_rect r)
{
    return x >= r.x && y >= r.y && x < r.x + r.width && y < r.y + r.height;
}

static ude_rect tab_rect(ude_rect area, int index)
{
    int w = 72;
    return ude_rect_make(area.x + 8 + index * (w + 4), area.y + 6, w, 22);
}

static ude_rect interval_rect(ude_rect area)
{
    return ude_rect_make(area.x + area.width - 134, area.y + 6, 56, 22);
}

static ude_rect refresh_rect(ude_rect area)
{
    return ude_rect_make(area.x + area.width - 72, area.y + 6, 62, 22);
}

static void draw_overview(ude_framebuffer *fb, ude_rect body, const umon_context *ctx)
{
    char buf[96];
    int half_w = (body.width - 30) / 2;
    int card_h = 84;
    int y = body.y + 8;

    /* CPU card */
    snprintf(buf, sizeof(buf), "CPU: %u%% (%u procs)",
             (unsigned int)ctx->cpu.total_pct, (unsigned int)ctx->cpu.total_procs);
    ude_fb_draw_text(fb, body.x + 12, y, buf, (ude_color){239, 240, 241}, 1, body);
    umon_ui_draw_bar(fb, ude_rect_make(body.x + 12, y + 14, half_w, 16),
                     ctx->cpu.total_pct, (ude_color){56, 182, 255}, NULL);

    /* Memory card */
    {
        uint32_t u_i = ctx->memory.used_kib / 1024U;
        uint32_t u_f = ((ctx->memory.used_kib % 1024U) * 100U) / 1024U;
        snprintf(buf, sizeof(buf), "RAM: %u.%02u / %u MiB (%u KiB)",
                 (unsigned int)u_i, (unsigned int)u_f,
                 (unsigned int)(ctx->memory.total_kib / 1024U),
                 (unsigned int)ctx->memory.used_kib);
    }
    ude_fb_draw_text(fb, body.x + 20 + half_w, y, buf, (ude_color){239, 240, 241}, 1, body);
    umon_ui_draw_bar(fb, ude_rect_make(body.x + 20 + half_w, y + 14, half_w, 16),
                     ctx->memory.used_pct, (ude_color){167, 139, 250}, NULL);

    y += 40;
    if (ctx->storage.fs_count > 0) {
        const umon_fs_info *fs = &ctx->storage.filesystems[0];
        snprintf(buf, sizeof(buf), "Disk (%s): %u / %u MiB (%u%%)",
                 fs->mount_point, (unsigned int)(fs->used_kib / 1024U),
                 (unsigned int)(fs->total_kib / 1024U), (unsigned int)fs->used_pct);
        ude_fb_draw_text(fb, body.x + 12, y, buf, (ude_color){239, 240, 241}, 1, body);
        umon_ui_draw_bar(fb, ude_rect_make(body.x + 12, y + 14, half_w, 16),
                         fs->used_pct, (ude_color){251, 191, 36}, NULL);
    }

    if (ctx->network.available) {
        snprintf(buf, sizeof(buf), "Net: RX %u / TX %u KiB/s",
                 (unsigned int)ctx->network.total_rx_kib_s,
                 (unsigned int)ctx->network.total_tx_kib_s);
    } else {
        snprintf(buf, sizeof(buf), "Net: Unavailable");
    }
    ude_fb_draw_text(fb, body.x + 20 + half_w, y, buf, (ude_color){239, 240, 241}, 1, body);

    y += 42;
    if (body.y + body.height - y >= card_h) {
        int gh = body.y + body.height - y - 8;
        umon_ui_draw_graph(fb, ude_rect_make(body.x + 12, y, half_w, gh),
                           &ctx->cpu.history, 100U, (ude_color){56, 182, 255}, "CPU", "%");
        umon_ui_draw_graph(fb, ude_rect_make(body.x + 20 + half_w, y, half_w, gh),
                           &ctx->memory.history, 100U, (ude_color){167, 139, 250}, "Memory", "%");
    }
}

static void draw_system_info(ude_framebuffer *fb, ude_rect body, const umon_context *ctx)
{
    char buf[96];
    int y = body.y + 12;

    snprintf(buf, sizeof(buf), "Operating System : %s %s",
             ctx->sys_info.os_name, ctx->sys_info.os_version);
    ude_fb_draw_text(fb, body.x + 14, y, buf, (ude_color){239, 240, 241}, 1, body);
    y += 20;

    snprintf(buf, sizeof(buf), "Kernel           : %s", ctx->sys_info.kernel_version);
    ude_fb_draw_text(fb, body.x + 14, y, buf, (ude_color){239, 240, 241}, 1, body);
    y += 20;

    snprintf(buf, sizeof(buf), "Hostname         : %s", ctx->sys_info.hostname);
    ude_fb_draw_text(fb, body.x + 14, y, buf, (ude_color){239, 240, 241}, 1, body);
    y += 20;

    snprintf(buf, sizeof(buf), "Architecture     : %s", ctx->sys_info.arch);
    ude_fb_draw_text(fb, body.x + 14, y, buf, (ude_color){239, 240, 241}, 1, body);
    y += 20;

    snprintf(buf, sizeof(buf), "Hardware         : %s", ctx->sys_info.hw_summary);
    ude_fb_draw_text(fb, body.x + 14, y, buf, (ude_color){239, 240, 241}, 1, body);
    y += 20;

    snprintf(buf, sizeof(buf), "Uptime           : %u seconds",
             (unsigned int)ctx->sys_info.uptime_seconds);
    ude_fb_draw_text(fb, body.x + 14, y, buf, (ude_color){56, 182, 255}, 1, body);
    y += 20;

    if (ctx->sys_info.boot_time_available) {
        snprintf(buf, sizeof(buf), "Boot Epoch       : %u", (unsigned int)ctx->sys_info.boot_time);
    } else {
        snprintf(buf, sizeof(buf), "Boot Epoch       : N/A");
    }
    ude_fb_draw_text(fb, body.x + 14, y, buf, (ude_color){152, 162, 174}, 1, body);
}

static void umon_window_draw(ude_window *window, ude_framebuffer *fb, ude_rect area, void *ctx_ptr)
{
    umon_context *ctx = (umon_context *)ctx_ptr;
    ude_rect body;
    char iv_lbl[16];
    (void)window;

    if (fb == NULL || ctx == NULL) {
        return;
    }

    ude_fb_fill_rect(fb, area, (ude_color){30, 34, 42});
    ude_fb_fill_rect(fb, ude_rect_make(area.x, area.y, area.width, 34), (ude_color){22, 26, 33});
    ude_fb_draw_hline(fb, area.x, area.y + 34, area.width, (ude_color){52, 59, 70});

    for (int i = 0; i < UMON_TAB_COUNT; i++) {
        ude_rect tr = tab_rect(area, i);
        bool active = ((int)ctx->active_tab == i);
        ude_fb_fill_rect(fb, tr, active ? (ude_color){56, 182, 255} : (ude_color){42, 48, 58});
        ude_fb_draw_text(fb, tr.x + 6, tr.y + 7, tab_labels[i],
                         active ? (ude_color){12, 18, 26} : (ude_color){239, 240, 241}, 1, tr);
    }

    {
        ude_rect ir = interval_rect(area);
        ude_rect rr = refresh_rect(area);
        snprintf(iv_lbl, sizeof(iv_lbl), "%us", (unsigned int)(ctx->sampler.interval_ms / 1000U));
        ude_fb_fill_rect(fb, ir, (ude_color){42, 48, 58});
        ude_fb_draw_text(fb, ir.x + 18, ir.y + 7, iv_lbl, (ude_color){239, 240, 241}, 1, ir);
        ude_fb_fill_rect(fb, rr, (ude_color){42, 48, 58});
        ude_fb_draw_text(fb, rr.x + 8, rr.y + 7, "Refresh", (ude_color){239, 240, 241}, 1, rr);
    }

    body = ude_rect_make(area.x, area.y + 35, area.width, area.height - 35);
    switch (ctx->active_tab) {
    case UMON_TAB_OVERVIEW:
        draw_overview(fb, body, ctx);
        break;
    case UMON_TAB_CPU:
        umon_ui_draw_cpu(fb, body, ctx);
        break;
    case UMON_TAB_MEMORY:
        umon_ui_draw_memory(fb, body, ctx);
        break;
    case UMON_TAB_PROCESSES:
        umon_ui_draw_processes(fb, body, ctx);
        break;
    case UMON_TAB_STORAGE:
        umon_ui_draw_storage(fb, body, ctx);
        break;
    case UMON_TAB_NETWORK:
        umon_ui_draw_network(fb, body, ctx);
        break;
    case UMON_TAB_SYSTEM:
        draw_system_info(fb, body, ctx);
        break;
    default:
        break;
    }
}

static bool umon_window_event(ude_window *window, const ude_event *ev, void *ctx_ptr)
{
    umon_context *ctx = (umon_context *)ctx_ptr;
    ude_rect area = ude_wm_window_content_area(window);
    ude_rect body = ude_rect_make(area.x, area.y + 35, area.width, area.height - 35);

    if (ctx == NULL || ev == NULL) {
        return false;
    }
    if (ev->type == UDE_EVENT_MOUSE_DOWN && ev->data.mouse.button == UDE_MOUSE_BUTTON_LEFT) {
        int x = ev->data.mouse.x;
        int y = ev->data.mouse.y;
        for (int i = 0; i < UMON_TAB_COUNT; i++) {
            if (pt_in(x, y, tab_rect(area, i))) {
                ctx->active_tab = (umon_tab)i;
                return true;
            }
        }
        if (pt_in(x, y, interval_rect(area))) {
            uint32_t next_ms = (ctx->sampler.interval_ms == 1000U)
                                   ? 2000U
                                   : ((ctx->sampler.interval_ms == 2000U) ? 5000U : 1000U);
            umon_sampler_set_interval(&ctx->sampler, next_ms);
            return true;
        }
        if (pt_in(x, y, refresh_rect(area))) {
            umonitor_sample(ctx, ude_platform_ticks_milliseconds(), true);
            return true;
        }
    }
    if (ctx->active_tab == UMON_TAB_PROCESSES) {
        return umon_ui_handle_processes_event(body, ev, ctx);
    }
    return false;
}

static void umon_window_close(ude_window *window, void *ctx_ptr)
{
    (void)window;
    if (ctx_ptr == g_umon) {
        free(g_umon);
        g_umon = NULL;
    }
}

bool umonitor_open_window(ude_window_manager *manager, const char *active_user)
{
    ude_window *win;
    if (manager == NULL) {
        return false;
    }
    win = ude_wm_window_by_title(manager, "UMonitor - System Monitor");
    if (win != NULL && g_umon != NULL) {
        ude_wm_restore_window(manager, win);
        ude_wm_focus_window(manager, win);
        umonitor_sample(g_umon, ude_platform_ticks_milliseconds(), true);
        return true;
    }
    if (g_umon == NULL) {
        g_umon = (umon_context *)calloc(1U, sizeof(umon_context));
        if (g_umon == NULL) {
            return false;
        }
        umonitor_init(g_umon, active_user);
    }
    umonitor_sample(g_umon, ude_platform_ticks_milliseconds(), true);

    win = ude_wm_create_window(manager, "UMonitor - System Monitor",
                               ude_rect_make(80, 48, 680, 390),
                               UDE_WINDOW_KIND_SYSTEM_INFORMATION);
    if (win == NULL) {
        free(g_umon);
        g_umon = NULL;
        return false;
    }
    g_umon->window = win;
    win->application_context = g_umon;
    win->draw = umon_window_draw;
    win->handle_event = umon_window_event;
    win->close = umon_window_close;
    return true;
}

bool umonitor_tick_window(uint64_t now_ms)
{
    if (g_umon == NULL || g_umon->window == NULL || !g_umon->window->in_use) {
        return false;
    }
    return umonitor_sample(g_umon, now_ms, false);
}

void umonitor_reset(void)
{
    if (g_umon != NULL) {
        free(g_umon);
        g_umon = NULL;
    }
}
