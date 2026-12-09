/* ReUnix project code; not part of original Research Unix V7.
 *
 * UMonitor: Full 7-tab UDE System Monitor over real V7 kernel telemetry
 * (CPU, Memory, Process table with sort/filter/terminate, Storage & Disk I/O,
 * Network status, System Info, and Open UDE Windows).
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <v7_sys.h>

#include "monitor.h"
#include "mw/mw_auth.h"
#include "mw/mw_theme.h"
#include "mw/mw_ui.h"
#include "mw/mw_v7host.h"

#define SYSMON_WIDTH 760
#define SYSMON_HEIGHT 500
#define SYSMON_HEADER_H 38
#define SYSMON_PROC_VISIBLE 12
#define SYSMON_PROC_ROW_H 22
#define SYSMON_PROC_Y 114

static mw_app sysmon_app;
static umon_context *sysmon_ctx_ptr;
#define sysmon_ctx (*sysmon_ctx_ptr)
static bool sysmon_initialized;
static int32_t sysmon_last_sec;
static char sysmon_status[96] = "Live V7 kernel telemetry (/dev/fb0 ioctls)";
static int sysmon_win_scroll;

static const char *const tab_names[UMON_TAB_COUNT] = {
    "Overview", "CPU", "Memory", "Processes", "Storage", "Network", "System"
};

static void draw_usage_bar(GR_WINDOW_ID wid, int x, int y, int w, int h,
                           uint16_t pct, GR_COLOR fill, const char *label)
{
    const mw_theme_palette *th = mw_theme_current();
    int fill_w;

    if (pct > 100U)
        pct = 100U;
    mw_fill_rect(wid, mw_gc, x, y, w, h, th->panel);
    fill_w = (w * (int)pct) / 100;
    if (fill_w > 0)
        mw_fill_rect(wid, mw_gc, x, y, fill_w, h, fill);
    mw_frame_rect(wid, mw_gc, x, y, w, h, th->card_border);
    if (label != NULL && label[0] != '\0')
        mw_draw_text_limited(wid, mw_gc, x + 6, y + 2, label, w / 8 - 1, th->panel_text);
}

static void draw_ring_graph(GR_WINDOW_ID wid, int x, int y, int w, int h,
                            const umon_ring_u16 *ring, uint16_t max_scale,
                            GR_COLOR line_color, const char *title, const char *unit)
{
    const mw_theme_palette *th = mw_theme_current();
    int gx = x + 8;
    int gy = y + 24;
    int gw = w - 16;
    int gh = h - 32;
    uint16_t latest = 0;
    uint16_t peak = 0;
    int count;
    int i;
    char hdr[48];

    mw_fill_rect(wid, mw_gc, x, y, w, h, th->card);
    mw_frame_rect(wid, mw_gc, x, y, w, h, th->card_border);

    count = (ring != NULL) ? ring->count : 0;
    if (count > 0) {
        latest = umon_ring_get(ring, count - 1);
        for (i = 0; i < count; i++) {
            uint16_t v = umon_ring_get(ring, i);
            if (v > peak)
                peak = v;
        }
    }
    if (max_scale == 0U)
        max_scale = (peak > 10U) ? peak : 10U;

    (void)snprintf(hdr, sizeof(hdr), "%s: %u%s (peak %u%s)",
                   title, (unsigned int)latest, unit, (unsigned int)peak, unit);
    mw_draw_text_limited(wid, mw_gc, gx, y + 6, hdr, gw / 8, th->panel_text);

    mw_fill_rect(wid, mw_gc, gx, gy, gw, gh, th->panel);
    mw_frame_rect(wid, mw_gc, gx, gy, gw, gh, th->card_border);

    /* Horizontal 25/50/75% gridlines */
    for (i = 1; i <= 3; i++) {
        int ly = gy + (gh * i) / 4;
        mw_fill_rect(wid, mw_gc, gx + 1, ly, gw - 2, 1, th->panel_hi);
    }

    if (count >= 2 && gw > 4 && gh > 4) {
        int prev_x = -1;
        int prev_y = -1;
        GrSetGCForeground(mw_gc, line_color);
        for (i = 0; i < count; i++) {
            uint16_t v = umon_ring_get(ring, i);
            int px;
            int py;

            if (v > max_scale)
                v = max_scale;
            px = gx + 2 + ((gw - 4) * i) / (UMON_HISTORY_CAPACITY - 1);
            py = gy + gh - 2 - (((gh - 4) * (int)v) / (int)max_scale);
            if (prev_x >= 0)
                GrLine(wid, mw_gc, prev_x, prev_y, px, py);
            else
                GrFillRect(wid, mw_gc, px, py, 2, 2);
            prev_x = px;
            prev_y = py;
        }
    }
}

static void draw_overview_tab(GR_WINDOW_ID wid)
{
    const mw_theme_palette *th = mw_theme_current();
    char buf[80];
    int i;

    draw_ring_graph(wid, 14, 48, 360, 174, &sysmon_ctx.cpu.history, 100U,
                    th->accent, "CPU Utilization", "%");
    draw_ring_graph(wid, 386, 48, 360, 174, &sysmon_ctx.memory.history, 100U,
                    th->accent2, "Memory Utilization", "%");

    /* Summary Card */
    mw_fill_rect(wid, mw_gc, 14, 232, 360, 126, th->card);
    mw_frame_rect(wid, mw_gc, 14, 232, 360, 126, th->card_border);
    mw_draw_text(wid, mw_gc, 24, 240, "Kernel Summary", th->accent);
    (void)snprintf(buf, sizeof(buf), "CPU: %u%%  (User %u%%  Sys %u%%  Idle %u%%)",
                   sysmon_ctx.cpu.total_pct, sysmon_ctx.cpu.user_pct,
                   sysmon_ctx.cpu.sys_pct, sysmon_ctx.cpu.idle_pct);
    mw_draw_text_limited(wid, mw_gc, 24, 264, buf, 42, th->panel_text);
    (void)snprintf(buf, sizeof(buf), "Load: %u.%02u / %u.%02u / %u.%02u  Procs: %u/%u",
                   sysmon_ctx.cpu.load_1m_x100 / 100U, sysmon_ctx.cpu.load_1m_x100 % 100U,
                   sysmon_ctx.cpu.load_5m_x100 / 100U, sysmon_ctx.cpu.load_5m_x100 % 100U,
                   sysmon_ctx.cpu.load_15m_x100 / 100U, sysmon_ctx.cpu.load_15m_x100 % 100U,
                   sysmon_ctx.cpu.runnable_procs, sysmon_ctx.cpu.total_procs);
    mw_draw_text_limited(wid, mw_gc, 24, 286, buf, 42, th->panel_text);
    (void)snprintf(buf, sizeof(buf), "RAM: %u / %u KiB (%u%%)  Free: %u KiB",
                   sysmon_ctx.memory.used_kib, sysmon_ctx.memory.total_kib,
                   sysmon_ctx.memory.used_pct, sysmon_ctx.memory.free_kib);
    mw_draw_text_limited(wid, mw_gc, 24, 308, buf, 42, th->panel_text);
    (void)snprintf(buf, sizeof(buf), "Uptime: %u s  |  Mounts: %d  |  User: %s",
                   sysmon_ctx.sys_info.uptime_seconds, sysmon_ctx.storage.fs_count,
                   sysmon_ctx.active_user);
    mw_draw_text_limited(wid, mw_gc, 24, 330, buf, 42, th->muted);

    /* Top Processes Card */
    mw_fill_rect(wid, mw_gc, 386, 232, 360, 126, th->card);
    mw_frame_rect(wid, mw_gc, 386, 232, 360, 126, th->card_border);
    mw_draw_text(wid, mw_gc, 396, 240, "Top Kernel Processes", th->accent);
    for (i = 0; i < sysmon_ctx.processes.count && i < 4; i++) {
        const umon_proc_info *p = &sysmon_ctx.processes.items[i];
        (void)snprintf(buf, sizeof(buf), "%4d %-12s %3u.%u%% %4u KiB",
                       (int)p->pid, p->name, p->cpu_pct_tenths / 10U,
                       p->cpu_pct_tenths % 10U, (unsigned int)p->mem_kib);
        mw_draw_text_limited(wid, mw_gc, 396, 264 + i * 20, buf, 42, th->panel_text);
    }

    /* Storage Summary Strip */
    mw_fill_rect(wid, mw_gc, 14, 368, SYSMON_WIDTH - 28, 96, th->card);
    mw_frame_rect(wid, mw_gc, 14, 368, SYSMON_WIDTH - 28, 96, th->card_border);
    mw_draw_text(wid, mw_gc, 24, 376, "Mounted Filesystems", th->accent);
    for (i = 0; i < sysmon_ctx.storage.fs_count && i < 2; i++) {
        const umon_fs_info *fs = &sysmon_ctx.storage.filesystems[i];
        (void)snprintf(buf, sizeof(buf), "%-10s %-8s %u / %u KiB (%u%%)",
                       fs->device, fs->mount_point, fs->used_kib,
                       fs->total_kib, fs->used_pct);
        draw_usage_bar(wid, 24, 400 + i * 28, SYSMON_WIDTH - 48, 20, fs->used_pct,
                       th->accent, buf);
    }
}

static void draw_cpu_tab(GR_WINDOW_ID wid)
{
    const mw_theme_palette *th = mw_theme_current();
    char buf[72];

    draw_ring_graph(wid, 14, 48, SYSMON_WIDTH - 28, 220, &sysmon_ctx.cpu.history,
                    100U, th->accent, "Real-Time CPU History", "%");

    mw_fill_rect(wid, mw_gc, 14, 280, SYSMON_WIDTH - 28, 184, th->card);
    mw_frame_rect(wid, mw_gc, 14, 280, SYSMON_WIDTH - 28, 184, th->card_border);
    mw_draw_text(wid, mw_gc, 26, 290, "CPU Breakdown (AT&T SVR4 sar/sadc delta)", th->accent);

    (void)snprintf(buf, sizeof(buf), "Total: %u%%", sysmon_ctx.cpu.total_pct);
    draw_usage_bar(wid, 26, 316, 330, 22, sysmon_ctx.cpu.total_pct, th->accent, buf);
    (void)snprintf(buf, sizeof(buf), "User: %u%%", sysmon_ctx.cpu.user_pct);
    draw_usage_bar(wid, 386, 316, 330, 22, sysmon_ctx.cpu.user_pct, th->accent2, buf);
    (void)snprintf(buf, sizeof(buf), "System: %u%%", sysmon_ctx.cpu.sys_pct);
    draw_usage_bar(wid, 26, 348, 330, 22, sysmon_ctx.cpu.sys_pct, MW_COLOR_WARNING, buf);
    (void)snprintf(buf, sizeof(buf), "Idle: %u%%", sysmon_ctx.cpu.idle_pct);
    draw_usage_bar(wid, 386, 348, 330, 22, sysmon_ctx.cpu.idle_pct, th->panel_hi, buf);

    (void)snprintf(buf, sizeof(buf), "Load Averages (EWMA): 1m=%u.%02u   5m=%u.%02u   15m=%u.%02u",
                   sysmon_ctx.cpu.load_1m_x100 / 100U, sysmon_ctx.cpu.load_1m_x100 % 100U,
                   sysmon_ctx.cpu.load_5m_x100 / 100U, sysmon_ctx.cpu.load_5m_x100 % 100U,
                   sysmon_ctx.cpu.load_15m_x100 / 100U, sysmon_ctx.cpu.load_15m_x100 % 100U);
    mw_draw_text(wid, mw_gc, 26, 392, buf, th->panel_text);
    (void)snprintf(buf, sizeof(buf), "Runnable: %u   Total Procs: %u   Uptime: %u sec",
                   sysmon_ctx.cpu.runnable_procs, sysmon_ctx.cpu.total_procs,
                   sysmon_ctx.sys_info.uptime_seconds);
    mw_draw_text(wid, mw_gc, 26, 420, buf, th->muted);
}

static void draw_memory_tab(GR_WINDOW_ID wid)
{
    const mw_theme_palette *th = mw_theme_current();
    char buf[80];
    uint16_t kpct = 0;

    draw_ring_graph(wid, 14, 48, SYSMON_WIDTH - 28, 220, &sysmon_ctx.memory.history,
                    100U, th->accent2, "Memory Utilization History", "%");

    mw_fill_rect(wid, mw_gc, 14, 280, SYSMON_WIDTH - 28, 184, th->card);
    mw_frame_rect(wid, mw_gc, 14, 280, SYSMON_WIDTH - 28, 184, th->card_border);
    mw_draw_text(wid, mw_gc, 26, 290, "Physical Memory Classification", th->accent);

    if (sysmon_ctx.memory.total_kib > 0U)
        kpct = (uint16_t)((sysmon_ctx.memory.kernel_kib * 100U) / sysmon_ctx.memory.total_kib);

    (void)snprintf(buf, sizeof(buf), "Used: %u / %u KiB (%u%%)",
                   sysmon_ctx.memory.used_kib, sysmon_ctx.memory.total_kib,
                   sysmon_ctx.memory.used_pct);
    draw_usage_bar(wid, 26, 316, SYSMON_WIDTH - 52, 22, sysmon_ctx.memory.used_pct,
                   th->accent2, buf);

    (void)snprintf(buf, sizeof(buf), "Free: %u KiB (%u pages)",
                   sysmon_ctx.memory.free_kib, sysmon_ctx.memory.free_pages);
    draw_usage_bar(wid, 26, 348, 330, 22, 100U - sysmon_ctx.memory.used_pct,
                   MW_COLOR_SUCCESS, buf);

    (void)snprintf(buf, sizeof(buf), "Kernel/Reserved: %u KiB", sysmon_ctx.memory.kernel_kib);
    draw_usage_bar(wid, 386, 348, 330, 22, kpct, MW_COLOR_WARNING, buf);

    (void)snprintf(buf, sizeof(buf), "Page Size: %u B   Used Pages: %u   Free Pages: %u",
                   sysmon_ctx.memory.page_size, sysmon_ctx.memory.used_pages,
                   sysmon_ctx.memory.free_pages);
    mw_draw_text(wid, mw_gc, 26, 392, buf, th->panel_text);
    (void)snprintf(buf, sizeof(buf), "Swap: %s",
                   sysmon_ctx.memory.swap_available ? "Active" : "V7 Coremap / Disk Swap");
    mw_draw_text(wid, mw_gc, 26, 420, buf, th->muted);
}

static void draw_processes_tab(GR_WINDOW_ID wid)
{
    const mw_theme_palette *th = mw_theme_current();
    int indices[UMON_MAX_PROCS];
    int match_count;
    int max_scroll;
    int row;
    char filter_lbl[48];

    /* Controls bar */
    mw_fill_rect(wid, mw_gc, 14, 48, SYSMON_WIDTH - 28, 34, th->card);
    mw_frame_rect(wid, mw_gc, 14, 48, SYSMON_WIDTH - 28, 34, th->card_border);
    mw_draw_button(wid, mw_gc, 22, 53, 82, 24, "Sort:CPU",
                   sysmon_ctx.processes.sort_mode == UMON_SORT_CPU,
                   sysmon_ctx.processes.sort_mode == UMON_SORT_CPU);
    mw_draw_button(wid, mw_gc, 110, 53, 82, 24, "Sort:MEM",
                   sysmon_ctx.processes.sort_mode == UMON_SORT_MEM,
                   sysmon_ctx.processes.sort_mode == UMON_SORT_MEM);
    mw_draw_button(wid, mw_gc, 198, 53, 82, 24, "Sort:PID",
                   sysmon_ctx.processes.sort_mode == UMON_SORT_PID,
                   sysmon_ctx.processes.sort_mode == UMON_SORT_PID);

    (void)snprintf(filter_lbl, sizeof(filter_lbl), "Filter: %s_",
                   sysmon_ctx.proc_filter);
    mw_fill_rect(wid, mw_gc, 290, 53, 290, 24, th->panel);
    mw_frame_rect(wid, mw_gc, 290, 53, 290, 24, th->card_border);
    mw_draw_text_limited(wid, mw_gc, 298, 57, filter_lbl, 34, th->panel_text);

    mw_draw_button(wid, mw_gc, 592, 53, 140, 24, "Terminate PID", false, true);

    /* Table Header */
    mw_fill_rect(wid, mw_gc, 14, 88, SYSMON_WIDTH - 28, 22, th->panel_hi);
    mw_draw_text(wid, mw_gc, 22, 91,
                 "  PID  PPID  UID   ST   CPU%   MEM(KiB)  COMMAND", th->accent);

    match_count = umon_process_filter(&sysmon_ctx.processes, sysmon_ctx.proc_filter,
                                      indices, UMON_MAX_PROCS);
    max_scroll = match_count > SYSMON_PROC_VISIBLE ? match_count - SYSMON_PROC_VISIBLE : 0;
    if (sysmon_ctx.proc_scroll < 0)
        sysmon_ctx.proc_scroll = 0;
    if (sysmon_ctx.proc_scroll > max_scroll)
        sysmon_ctx.proc_scroll = max_scroll;

    for (row = 0; row < SYSMON_PROC_VISIBLE && sysmon_ctx.proc_scroll + row < match_count; row++) {
        const umon_proc_info *p = &sysmon_ctx.processes.items[indices[sysmon_ctx.proc_scroll + row]];
        int y = SYSMON_PROC_Y + row * SYSMON_PROC_ROW_H;
        bool sel = (p->pid == sysmon_ctx.selected_proc_pid);
        char line[96];

        if (sel)
            mw_fill_rect(wid, mw_gc, 14, y, SYSMON_WIDTH - 28, SYSMON_PROC_ROW_H - 1, th->select);
        else
            mw_fill_rect(wid, mw_gc, 14, y, SYSMON_WIDTH - 28, SYSMON_PROC_ROW_H - 1,
                         (row & 1) ? th->card : th->panel);

        (void)snprintf(line, sizeof(line), "%5d %5d %4d    %c  %3u.%u%%  %7u   %-24s",
                       (int)p->pid, (int)p->ppid, (int)p->uid, p->state_char,
                       p->cpu_pct_tenths / 10U, p->cpu_pct_tenths % 10U,
                       (unsigned int)p->mem_kib, p->name);
        mw_draw_text_limited(wid, mw_gc, 22, y + 3, line, 86,
                             sel ? th->select_text : th->panel_text);
    }

    (void)snprintf(filter_lbl, sizeof(filter_lbl), "Showing %d / %d kernel processes",
                   match_count, sysmon_ctx.processes.count);
    mw_draw_text(wid, mw_gc, 16, 442, filter_lbl, th->muted);
}

static void draw_storage_tab(GR_WINDOW_ID wid)
{
    const mw_theme_palette *th = mw_theme_current();
    char buf[84];
    int i;

    mw_fill_rect(wid, mw_gc, 14, 48, SYSMON_WIDTH - 28, 200, th->card);
    mw_frame_rect(wid, mw_gc, 14, 48, SYSMON_WIDTH - 28, 200, th->card_border);
    mw_draw_text(wid, mw_gc, 26, 56, "Mounted Research Unix V7 Filesystems", th->accent);

    for (i = 0; i < sysmon_ctx.storage.fs_count && i < 4; i++) {
        const umon_fs_info *fs = &sysmon_ctx.storage.filesystems[i];
        int y = 84 + i * 38;
        (void)snprintf(buf, sizeof(buf), "%s on %s (%s): %u / %u KiB (%u%%) %s",
                       fs->device, fs->mount_point, fs->fs_type,
                       fs->used_kib, fs->total_kib, fs->used_pct,
                       fs->readonly ? "[RO]" : "[RW]");
        draw_usage_bar(wid, 26, y, SYSMON_WIDTH - 52, 24, fs->used_pct, th->accent, buf);
    }
    if (sysmon_ctx.storage.fs_count == 0)
        mw_draw_text(wid, mw_gc, 26, 90, "No filesystem telemetry available.", th->muted);

    draw_ring_graph(wid, 14, 260, SYSMON_WIDTH - 28, 204,
                    &sysmon_ctx.storage.io.history, 0U, th->accent2,
                    sysmon_ctx.storage.io.io_available ? "Disk I/O (ops/s)" : "Disk I/O (Unavailable)",
                    " ops/s");
}

static void draw_network_tab(GR_WINDOW_ID wid)
{
    const mw_theme_palette *th = mw_theme_current();
    char buf[84];
    int i;

    mw_fill_rect(wid, mw_gc, 14, 48, SYSMON_WIDTH - 28, 200, th->card);
    mw_frame_rect(wid, mw_gc, 14, 48, SYSMON_WIDTH - 28, 200, th->card_border);
    mw_draw_text(wid, mw_gc, 26, 58, "Network Interfaces & Telemetry", th->accent);

    if (!sysmon_ctx.network.available || sysmon_ctx.network.count == 0) {
        mw_draw_text_limited(wid, mw_gc, 26, 94,
                             sysmon_ctx.network.status_note[0]
                                 ? sysmon_ctx.network.status_note
                                 : "No network interface driver active in V7 kernel.",
                             80, th->panel_text);
        mw_draw_text(wid, mw_gc, 26, 122,
                     "ReUnix reports real kernel state only and never fabricates packets.",
                     th->muted);
    } else {
        for (i = 0; i < sysmon_ctx.network.count && i < 5; i++) {
            const umon_net_iface *ifc = &sysmon_ctx.network.ifaces[i];
            (void)snprintf(buf, sizeof(buf), "%-10s %s  RX:%u KiB/s  TX:%u KiB/s  Err:%u",
                           ifc->name, ifc->up ? "UP" : "DOWN",
                           (unsigned int)ifc->rx_kib_s, (unsigned int)ifc->tx_kib_s,
                           (unsigned int)(ifc->rx_errors + ifc->tx_errors));
            mw_draw_text_limited(wid, mw_gc, 26, 90 + i * 24, buf, 80, th->panel_text);
        }
    }

    draw_ring_graph(wid, 14, 260, SYSMON_WIDTH - 28, 204,
                    &sysmon_ctx.network.history, 0U, th->accent, "Network Throughput", " KiB/s");
}

static void draw_system_tab(GR_WINDOW_ID wid)
{
    const mw_theme_palette *th = mw_theme_current();
    char buf[90];
    int row = 0;
    int open_idx = 0;
    int i;

    mw_fill_rect(wid, mw_gc, 14, 48, SYSMON_WIDTH - 28, 174, th->card);
    mw_frame_rect(wid, mw_gc, 14, 48, SYSMON_WIDTH - 28, 174, th->card_border);
    mw_draw_text(wid, mw_gc, 26, 56, "System & Session Information", th->accent);

    (void)snprintf(buf, sizeof(buf), "OS: %s %s   Kernel: %s",
                   sysmon_ctx.sys_info.os_name, sysmon_ctx.sys_info.os_version,
                   sysmon_ctx.sys_info.kernel_version);
    mw_draw_text_limited(wid, mw_gc, 26, 82, buf, 82, th->panel_text);
    (void)snprintf(buf, sizeof(buf), "Arch: %s   Host: %s   Hardware: %s",
                   sysmon_ctx.sys_info.arch, sysmon_ctx.sys_info.hostname,
                   sysmon_ctx.sys_info.hw_summary);
    mw_draw_text_limited(wid, mw_gc, 26, 106, buf, 82, th->panel_text);
    (void)snprintf(buf, sizeof(buf), "User: %s (UID %d)   Session PID: %d   Uptime: %u sec",
                   sysmon_ctx.active_user, (int)sysmon_ctx.caller_uid,
                   v7_getpid(), sysmon_ctx.sys_info.uptime_seconds);
    mw_draw_text_limited(wid, mw_gc, 26, 130, buf, 82, th->panel_text);

    /* Open UDE Desktop Windows with Focus/Close */
    mw_fill_rect(wid, mw_gc, 14, 232, SYSMON_WIDTH - 28, 232, th->card);
    mw_frame_rect(wid, mw_gc, 14, 232, SYSMON_WIDTH - 28, 232, th->card_border);
    mw_draw_text(wid, mw_gc, 26, 240, "Open UDE Desktop Applications", th->accent);
    for (i = 0; i < mw_app_count() && row < 7; i++) {
        mw_app *item = mw_app_at(i);
        int y;

        if (item == NULL || !item->open)
            continue;
        if (open_idx++ < sysmon_win_scroll)
            continue;
        y = 268 + row * 26;
        mw_fill_rect(wid, mw_gc, 24, y, SYSMON_WIDTH - 48, 22, th->panel);
        mw_draw_icon_glyph(wid, mw_gc, 30, y + 3, 16, item->id);
        mw_draw_text(wid, mw_gc, 54, y + 3, item->title, th->panel_text);
        mw_draw_button(wid, mw_gc, SYSMON_WIDTH - 160, y + 2, 58, 18, "Focus", false, false);
        mw_draw_button(wid, mw_gc, SYSMON_WIDTH - 94, y + 2, 58, 18, "Close", false, true);
        row++;
    }
}

static void sysmon_draw(mw_app *app)
{
    const mw_theme_palette *th = mw_theme_current();
    GR_WINDOW_ID wid = app->wid;
    int i;

    if (sysmon_ctx_ptr == NULL)
        return;

    mw_fill_rect(wid, mw_gc, 0, 0, SYSMON_WIDTH, SYSMON_HEIGHT, th->panel);
    mw_fill_rect(wid, mw_gc, 0, 0, SYSMON_WIDTH, SYSMON_HEADER_H, th->panel_hi);
    mw_fill_rect(wid, mw_gc, 0, SYSMON_HEADER_H - 1, SYSMON_WIDTH, 2, th->accent);

    for (i = 0; i < UMON_TAB_COUNT; i++) {
        bool active = (sysmon_ctx.active_tab == (umon_tab)i);
        mw_draw_button(wid, mw_gc, 10 + i * 92, 6, 86, 26, tab_names[i], active, active);
    }
    mw_draw_button(wid, mw_gc, SYSMON_WIDTH - 92, 6, 80, 26, "Refresh", false, true);

    switch (sysmon_ctx.active_tab) {
    case UMON_TAB_OVERVIEW:
        draw_overview_tab(wid);
        break;
    case UMON_TAB_CPU:
        draw_cpu_tab(wid);
        break;
    case UMON_TAB_MEMORY:
        draw_memory_tab(wid);
        break;
    case UMON_TAB_PROCESSES:
        draw_processes_tab(wid);
        break;
    case UMON_TAB_STORAGE:
        draw_storage_tab(wid);
        break;
    case UMON_TAB_NETWORK:
        draw_network_tab(wid);
        break;
    case UMON_TAB_SYSTEM:
        draw_system_tab(wid);
        break;
    default:
        break;
    }

    mw_fill_rect(wid, mw_gc, 0, SYSMON_HEIGHT - 24, SYSMON_WIDTH, 24, th->panel_hi);
    mw_draw_text_limited(wid, mw_gc, 12, SYSMON_HEIGHT - 20, sysmon_status, 90,
                         th->panel_text);
    GrFlush();
}

static void sysmon_event(mw_app *app, GR_EVENT *event)
{
    if (sysmon_ctx_ptr == NULL)
        return;
    if (event->type == GR_EVENT_TYPE_EXPOSURE && event->exposure.wid == app->wid) {
        sysmon_draw(app);
    } else if (event->type == GR_EVENT_TYPE_BUTTON_DOWN && event->button.wid == app->wid) {
        int x = event->button.x;
        int y = event->button.y;
        int i;

        GrSetFocus(app->wid);
        if ((event->button.changebuttons & GR_BUTTON_SCROLLUP) != 0) {
            if (sysmon_ctx.active_tab == UMON_TAB_PROCESSES && sysmon_ctx.proc_scroll > 0)
                sysmon_ctx.proc_scroll -= 3;
            else if (sysmon_ctx.active_tab == UMON_TAB_SYSTEM && sysmon_win_scroll > 0)
                sysmon_win_scroll--;
            sysmon_draw(app);
            return;
        } else if ((event->button.changebuttons & GR_BUTTON_SCROLLDN) != 0) {
            if (sysmon_ctx.active_tab == UMON_TAB_PROCESSES)
                sysmon_ctx.proc_scroll += 3;
            else if (sysmon_ctx.active_tab == UMON_TAB_SYSTEM)
                sysmon_win_scroll++;
            sysmon_draw(app);
            return;
        }

        if (y >= 6 && y < 32) {
            for (i = 0; i < UMON_TAB_COUNT; i++) {
                int bx = 10 + i * 92;
                if (x >= bx && x < bx + 86) {
                    sysmon_ctx.active_tab = (umon_tab)i;
                    sysmon_draw(app);
                    return;
                }
            }
            if (x >= SYSMON_WIDTH - 92 && x < SYSMON_WIDTH - 12) {
                int32_t now_s = v7_time(NULL);
                sysmon_last_sec = now_s;
                umonitor_sample(&sysmon_ctx, (uint64_t)now_s * 1000ULL, true);
                (void)snprintf(sysmon_status, sizeof(sysmon_status), "Sample refreshed");
                sysmon_draw(app);
                return;
            }
        }

        if (sysmon_ctx.active_tab == UMON_TAB_PROCESSES) {
            if (y >= 53 && y < 77) {
                if (x >= 22 && x < 104)
                    umon_process_sort(&sysmon_ctx.processes, UMON_SORT_CPU);
                else if (x >= 110 && x < 192)
                    umon_process_sort(&sysmon_ctx.processes, UMON_SORT_MEM);
                else if (x >= 198 && x < 280)
                    umon_process_sort(&sysmon_ctx.processes, UMON_SORT_PID);
                else if (x >= 592 && x < 732) {
                    const umon_proc_info *target = NULL;
                    for (i = 0; i < sysmon_ctx.processes.count; i++) {
                        if (sysmon_ctx.processes.items[i].pid == sysmon_ctx.selected_proc_pid) {
                            target = &sysmon_ctx.processes.items[i];
                            break;
                        }
                    }
                    if (target == NULL) {
                        (void)snprintf(sysmon_status, sizeof(sysmon_status),
                                       "Select a process first");
                    } else {
                        (void)umon_process_terminate(target, sysmon_ctx.caller_uid,
                                                     sysmon_ctx.caller_is_admin,
                                                     sysmon_status, sizeof(sysmon_status));
                        umonitor_sample(&sysmon_ctx, (uint64_t)v7_time(NULL) * 1000ULL, true);
                    }
                }
                sysmon_draw(app);
            } else if (y >= SYSMON_PROC_Y &&
                       y < SYSMON_PROC_Y + SYSMON_PROC_VISIBLE * SYSMON_PROC_ROW_H) {
                int indices[UMON_MAX_PROCS];
                int match_count = umon_process_filter(&sysmon_ctx.processes,
                                                      sysmon_ctx.proc_filter,
                                                      indices, UMON_MAX_PROCS);
                int row = (y - SYSMON_PROC_Y) / SYSMON_PROC_ROW_H;
                int idx = sysmon_ctx.proc_scroll + row;
                if (idx >= 0 && idx < match_count) {
                    sysmon_ctx.selected_proc_index = indices[idx];
                    sysmon_ctx.selected_proc_pid =
                        sysmon_ctx.processes.items[indices[idx]].pid;
                    (void)snprintf(sysmon_status, sizeof(sysmon_status),
                                   "Selected PID %d (%s)",
                                   (int)sysmon_ctx.selected_proc_pid,
                                   sysmon_ctx.processes.items[indices[idx]].name);
                    sysmon_draw(app);
                }
            }
        } else if (sysmon_ctx.active_tab == UMON_TAB_SYSTEM && y >= 268) {
            int target_row = (y - 268) / 26;
            int row = 0;
            int open_idx = 0;
            for (i = 0; i < mw_app_count(); i++) {
                mw_app *item = mw_app_at(i);
                if (item == NULL || !item->open)
                    continue;
                if (open_idx++ < sysmon_win_scroll)
                    continue;
                if (row == target_row) {
                    if (x >= SYSMON_WIDTH - 160 && x < SYSMON_WIDTH - 102)
                        mw_app_restore(item);
                    else if (x >= SYSMON_WIDTH - 94 && x < SYSMON_WIDTH - 36)
                        mw_app_close(item);
                    break;
                }
                row++;
            }
            if (app->open)
                sysmon_draw(app);
        }
    } else if (event->type == GR_EVENT_TYPE_KEY_DOWN && event->keystroke.wid == app->wid) {
        GR_KEY key = event->keystroke.ch;

        if (sysmon_ctx.active_tab == UMON_TAB_PROCESSES) {
            size_t flen = strlen(sysmon_ctx.proc_filter);
            if (key == MWKEY_PAGEUP) {
                sysmon_ctx.proc_scroll -= SYSMON_PROC_VISIBLE;
                if (sysmon_ctx.proc_scroll < 0)
                    sysmon_ctx.proc_scroll = 0;
            } else if (key == MWKEY_PAGEDOWN) {
                sysmon_ctx.proc_scroll += SYSMON_PROC_VISIBLE;
            } else if (key == MWKEY_BACKSPACE) {
                if (flen > 0U)
                    sysmon_ctx.proc_filter[flen - 1U] = '\0';
            } else if (key == MWKEY_ESCAPE) {
                sysmon_ctx.proc_filter[0] = '\0';
            } else if (key >= 32 && key < 127 &&
                       flen + 1U < sizeof(sysmon_ctx.proc_filter)) {
                sysmon_ctx.proc_filter[flen] = (char)key;
                sysmon_ctx.proc_filter[flen + 1U] = '\0';
            }
            sysmon_draw(app);
        }
    }
}

static void sysmon_tick(mw_app *app)
{
    int32_t now_sec = v7_time(NULL);

    if (!sysmon_initialized || sysmon_ctx_ptr == NULL)
        return;
    if (now_sec > sysmon_last_sec) {
        sysmon_last_sec = now_sec;
        if (umonitor_sample(&sysmon_ctx, (uint64_t)now_sec * 1000ULL, true))
            sysmon_draw(app);
    }
}

static void sysmon_open(mw_app *app)
{
    mw_passwd_entry ent;
    const char *uname = "reunix";

    app->x = 240;
    app->y = 80;
    if (sysmon_ctx_ptr == NULL) {
        sysmon_ctx_ptr = (umon_context *)calloc(1, sizeof(*sysmon_ctx_ptr));
        if (sysmon_ctx_ptr == NULL)
            return;
    }
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       SYSMON_WIDTH, SYSMON_HEIGHT, MW_COLOR_PANEL))
        return;
    if (mw_auth_find_uid(MW_AUTH_PASSWD_PATH, v7_getuid(), &ent))
        uname = ent.name;
    umonitor_init(&sysmon_ctx, uname);
    sysmon_initialized = true;
    sysmon_last_sec = v7_time(NULL);
    umonitor_sample(&sysmon_ctx, (uint64_t)sysmon_last_sec * 1000ULL, true);
    sysmon_draw(app);
}

static void sysmon_close(mw_app *app)
{
    (void)app;
    sysmon_initialized = false;
    if (sysmon_ctx_ptr != NULL) {
        free(sysmon_ctx_ptr);
        sysmon_ctx_ptr = NULL;
    }
}

void mw_sysmon_register(void)
{
    memset(&sysmon_app, 0, sizeof(sysmon_app));
    sysmon_app.id = "sysmon";
    sysmon_app.title = "UMonitor";
    sysmon_app.subtitle = "CPU, RAM, Procs, Disk";
    sysmon_app.open_window = sysmon_open;
    sysmon_app.draw = sysmon_draw;
    sysmon_app.event = sysmon_event;
    sysmon_app.tick = sysmon_tick;
    sysmon_app.close = sysmon_close;
    mw_app_register(&sysmon_app);
}

void mw_sysmon_open_processes(void)
{
    mw_app_launch("sysmon");
    if (sysmon_ctx_ptr != NULL) {
        sysmon_ctx.active_tab = UMON_TAB_PROCESSES;
        sysmon_draw(&sysmon_app);
    }
}
