/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "umate/umate_app.h"
#include "umate/umate_theme.h"
#include "monitor.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <v7_sys.h>

static umate_app sysmon_app;
static umon_context *mon_ctx;
static int32_t last_sec;
static char mon_status[72] = "Live AT&T Unix kernel telemetry (/dev/fb0 ioctls)";

static const char *const tab_labels[4] = {
    "Overview", "Processes", "Storage", "System"
};

static void draw_bar(umate_canvas *cv, int x, int y, int w, int h,
                     uint16_t pct, uint32_t fill, const char *label)
{
    const umate_theme *th = umate_theme_current();
    int fw;

    if (pct > 100U)
        pct = 100U;
    umate_fill_rect(cv, x, y, w, h, th->panel);
    fw = (w * (int)pct) / 100;
    if (fw > 0)
        umate_fill_rect(cv, x, y, fw, h, fill);
    umate_frame_rect(cv, x, y, w, h, th->border);
    if (label != NULL)
        umate_draw_text_limited(cv, x + 6, y + 2, label, (w - 10) / 8, th->panel_text);
}

static void sysmon_draw(umate_app *app, umate_canvas *cv, int x, int y, int w, int h)
{
    const umate_theme *th = umate_theme_current();
    char buf[80];
    int i;

    (void)app;
    if (mon_ctx == NULL)
        return;
    umate_fill_rect(cv, x, y, w, h, th->window_bg);
    umate_fill_rect(cv, x, y, w, 34, th->panel);

    for (i = 0; i < 4; i++) {
        int tab_id = (i == 0) ? UMON_TAB_OVERVIEW :
                     (i == 1) ? UMON_TAB_PROCESSES :
                     (i == 2) ? UMON_TAB_STORAGE : UMON_TAB_SYSTEM;
        bool act = ((int)mon_ctx->active_tab == tab_id);
        umate_draw_button(cv, x + 8 + i * 112, y + 5, 104, 24, tab_labels[i], act, act);
    }
    umate_draw_button(cv, x + w - 92, y + 5, 82, 24, "Refresh", false, true);

    if (mon_ctx->active_tab == UMON_TAB_OVERVIEW) {
        (void)snprintf(buf, sizeof(buf), "CPU: %u%% (User %u%% Sys %u%%)",
                       mon_ctx->cpu.total_pct, mon_ctx->cpu.user_pct, mon_ctx->cpu.sys_pct);
        umate_draw_text(cv, x + 16, y + 50, buf, th->window_text);
        draw_bar(cv, x + 16, y + 72, w - 32, 22, mon_ctx->cpu.total_pct, th->accent, buf);

        (void)snprintf(buf, sizeof(buf), "RAM: %u / %u KiB (%u%%)  Free: %u KiB",
                       mon_ctx->memory.used_kib, mon_ctx->memory.total_kib,
                       mon_ctx->memory.used_pct, mon_ctx->memory.free_kib);
        umate_draw_text(cv, x + 16, y + 112, buf, th->window_text);
        draw_bar(cv, x + 16, y + 134, w - 32, 22, mon_ctx->memory.used_pct,
                 UMATE_RGB(60, 195, 120), buf);

        (void)snprintf(buf, sizeof(buf), "Uptime: %u s  |  Procs: %d  |  Mounts: %d",
                       mon_ctx->sys_info.uptime_seconds,
                       mon_ctx->processes.count, mon_ctx->storage.fs_count);
        umate_draw_text(cv, x + 16, y + 174, buf, th->window_text);
    } else if (mon_ctx->active_tab == UMON_TAB_PROCESSES) {
        int vis = (h - 90) / 22;
        umate_draw_button(cv, x + w - 186, y + 5, 84, 24, "Kill PID", false, false);
        for (i = 0; i < vis && i < mon_ctx->processes.count; i++) {
            const umon_proc_info *pr = &mon_ctx->processes.items[i];
            int ry = y + 44 + i * 22;
            bool sel = (i == mon_ctx->selected_proc_index);

            if (sel)
                umate_fill_rect(cv, x + 10, ry, w - 20, 20, th->select);
            (void)snprintf(buf, sizeof(buf), "PID %3d  UID %4d  %-14s %4u KiB  %3u.%u%%",
                           (int)pr->pid, (int)pr->uid, pr->name,
                           pr->mem_kib, pr->cpu_pct_tenths / 10U, pr->cpu_pct_tenths % 10U);
            umate_draw_text_limited(cv, x + 16, ry + 2, buf, (w - 30) / 8,
                                    sel ? th->select_text : th->window_text);
        }
    } else if (mon_ctx->active_tab == UMON_TAB_STORAGE) {
        for (i = 0; i < mon_ctx->storage.fs_count && i < 6; i++) {
            const umon_fs_info *fs = &mon_ctx->storage.filesystems[i];
            int ry = y + 50 + i * 44;
            (void)snprintf(buf, sizeof(buf), "%s -> %s  (%u / %u KiB, %u%%)",
                           fs->device, fs->mount_point, fs->used_kib,
                           fs->total_kib, fs->used_pct);
            umate_draw_text_limited(cv, x + 16, ry, buf, (w - 30) / 8, th->window_text);
            draw_bar(cv, x + 16, ry + 18, w - 32, 16, fs->used_pct, th->accent, NULL);
        }
    } else {
        (void)snprintf(buf, sizeof(buf), "OS: %s %s (%s)",
                       mon_ctx->sys_info.os_name, mon_ctx->sys_info.os_version,
                       mon_ctx->sys_info.arch);
        umate_draw_text_limited(cv, x + 16, y + 54, buf, (w - 30) / 8, th->window_text);
        (void)snprintf(buf, sizeof(buf), "Kernel: %s", mon_ctx->sys_info.kernel_version);
        umate_draw_text_limited(cv, x + 16, y + 80, buf, (w - 30) / 8, th->window_text);
        (void)snprintf(buf, sizeof(buf), "User UID: %d   Uptime: %u s",
                       (int)mon_ctx->caller_uid, mon_ctx->sys_info.uptime_seconds);
        umate_draw_text_limited(cv, x + 16, y + 106, buf, (w - 30) / 8, th->window_text);
    }

    umate_fill_rect(cv, x, y + h - 22, w, 22, th->panel_hi);
    umate_draw_text_limited(cv, x + 10, y + h - 19, mon_status, (w - 20) / 8, th->panel_text);
}

static void sysmon_click(umate_app *app, int rx, int ry, int btn, bool dbl)
{
    int i;

    (void)btn;
    (void)dbl;
    if (mon_ctx == NULL)
        return;
    if (ry < 34) {
        if (rx >= app->def_w - 92) {
            (void)umonitor_sample(mon_ctx, (uint64_t)v7_time(NULL) * 1000ULL, true);
            return;
        }
        if (mon_ctx->active_tab == UMON_TAB_PROCESSES &&
            rx >= app->def_w - 186 && rx < app->def_w - 102) {
            if (mon_ctx->selected_proc_index >= 0 &&
                mon_ctx->selected_proc_index < mon_ctx->processes.count) {
                int32_t pid = mon_ctx->processes.items[mon_ctx->selected_proc_index].pid;
                if (pid <= 1)
                    (void)snprintf(mon_status, sizeof(mon_status), "Protected system PID %d", (int)pid);
                else if (v7_kill((int)pid, 15) == 0)
                    (void)snprintf(mon_status, sizeof(mon_status), "Sent SIGTERM to PID %d", (int)pid);
                else
                    (void)snprintf(mon_status, sizeof(mon_status), "Permission denied on PID %d", (int)pid);
            }
            return;
        }
        for (i = 0; i < 4; i++) {
            if (rx >= 8 + i * 112 && rx < 8 + i * 112 + 104) {
                mon_ctx->active_tab = (i == 0) ? UMON_TAB_OVERVIEW :
                                      (i == 1) ? UMON_TAB_PROCESSES :
                                      (i == 2) ? UMON_TAB_STORAGE : UMON_TAB_SYSTEM;
                return;
            }
        }
    } else if (mon_ctx->active_tab == UMON_TAB_PROCESSES && ry >= 44) {
        int idx = (ry - 44) / 22;
        if (idx >= 0 && idx < mon_ctx->processes.count)
            mon_ctx->selected_proc_index = idx;
    }
}

static void sysmon_tick(umate_app *app)
{
    int32_t now = v7_time(NULL);

    (void)app;
    if (mon_ctx == NULL)
        return;
    if (now > last_sec) {
        last_sec = now;
        if (umonitor_sample(mon_ctx, (uint64_t)now * 1000ULL, true))
            umate_shell_mark_dirty();
    }
}

static void sysmon_open(umate_app *app)
{
    (void)app;
    if (mon_ctx == NULL) {
        mon_ctx = (umon_context *)calloc(1, sizeof(*mon_ctx));
        if (mon_ctx == NULL)
            return;
        umonitor_init(mon_ctx, "reunix");
        last_sec = v7_time(NULL);
        (void)umonitor_sample(mon_ctx, (uint64_t)last_sec * 1000ULL, true);
    }
}

static void sysmon_close(umate_app *app)
{
    (void)app;
    free(mon_ctx);
    mon_ctx = NULL;
}

void umate_sysmon_open_tasks(void)
{
    umate_app_launch("sysmon");
    if (mon_ctx != NULL)
        mon_ctx->active_tab = UMON_TAB_PROCESSES;
}

void umate_sysmon_register(void)
{
    memset(&sysmon_app, 0, sizeof(sysmon_app));
    sysmon_app.id = "sysmon";
    sysmon_app.title = "UMonitor";
    sysmon_app.subtitle = "Real kernel CPU, RAM, Procs";
    sysmon_app.cat = UMATE_CAT_SYSTEM;
    sysmon_app.def_w = 640;
    sysmon_app.def_h = 400;
    sysmon_app.open_cb = sysmon_open;
    sysmon_app.draw_cb = sysmon_draw;
    sysmon_app.click_cb = sysmon_click;
    sysmon_app.tick_cb = sysmon_tick;
    sysmon_app.close_cb = sysmon_close;
    umate_app_register(&sysmon_app);
}
