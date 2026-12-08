/* ReUnix project code; not part of original Research Unix V7. */

#include "monitor.h"
#include "ude/ude_fb.h"

#include <stdio.h>
#include <string.h>

static bool pt_in(int x, int y, ude_rect r)
{
    return x >= r.x && y >= r.y && x < r.x + r.width && y < r.y + r.height;
}

static ude_rect proc_sort_cpu_rect(ude_rect area) { return ude_rect_make(area.x + 12, area.y + 6, 76, 20); }
static ude_rect proc_sort_mem_rect(ude_rect area) { return ude_rect_make(area.x + 94, area.y + 6, 76, 20); }
static ude_rect proc_filter_rect(ude_rect area)   { return ude_rect_make(area.x + 178, area.y + 6, area.width - 280, 20); }
static ude_rect proc_end_rect(ude_rect area)      { return ude_rect_make(area.x + area.width - 96, area.y + 6, 84, 20); }

void umon_ui_draw_processes(ude_framebuffer *fb, ude_rect area, const umon_context *ctx)
{
    int filtered[UMON_MAX_PROCS];
    int match_count;
    int y;
    char hdr[96];

    if (fb == NULL || ctx == NULL) {
        return;
    }

    {
        ude_rect sc = proc_sort_cpu_rect(area);
        ude_rect sm = proc_sort_mem_rect(area);
        ude_rect fb_box = proc_filter_rect(area);
        ude_rect eb = proc_end_rect(area);
        char fdisp[48];

        ude_fb_fill_rect(fb, sc, ctx->processes.sort_mode == UMON_SORT_CPU
                                     ? (ude_color){56, 182, 255}
                                     : (ude_color){42, 48, 58});
        ude_fb_draw_text(fb, sc.x + 8, sc.y + 6, "Sort:CPU",
                         ctx->processes.sort_mode == UMON_SORT_CPU
                             ? (ude_color){12, 18, 26}
                             : (ude_color){239, 240, 241}, 1, sc);

        ude_fb_fill_rect(fb, sm, ctx->processes.sort_mode == UMON_SORT_MEM
                                     ? (ude_color){56, 182, 255}
                                     : (ude_color){42, 48, 58});
        ude_fb_draw_text(fb, sm.x + 8, sm.y + 6, "Sort:Mem",
                         ctx->processes.sort_mode == UMON_SORT_MEM
                             ? (ude_color){12, 18, 26}
                             : (ude_color){239, 240, 241}, 1, sm);

        ude_fb_fill_rect(fb, fb_box, (ude_color){22, 26, 33});
        ude_fb_draw_outline(fb, fb_box, 1, (ude_color){52, 59, 70});
        snprintf(fdisp, sizeof(fdisp), "Filter: %s",
                 ctx->proc_filter[0] != '\0' ? ctx->proc_filter : "(type)");
        ude_fb_draw_text(fb, fb_box.x + 6, fb_box.y + 6, fdisp,
                         (ude_color){152, 162, 174}, 1, fb_box);

        ude_fb_fill_rect(fb, eb, (ude_color){239, 68, 68});
        ude_fb_draw_text(fb, eb.x + 8, eb.y + 6, "End Proc", (ude_color){252, 252, 252}, 1, eb);
    }

    y = area.y + 32;
    snprintf(hdr, sizeof(hdr), "PID   PPID  USER    ST  CPU%%   MEM(K)  PRI  NAME");
    ude_fb_draw_text(fb, area.x + 12, y, hdr, (ude_color){56, 182, 255}, 1, area);
    y += 14;

    match_count = umon_process_filter(&ctx->processes, ctx->proc_filter, filtered, UMON_MAX_PROCS);
    for (int r = ctx->proc_scroll; r < match_count && y + 16 <= area.y + area.height - 34; r++) {
        int idx = filtered[r];
        const umon_proc_info *p = &ctx->processes.items[idx];
        ude_rect row = ude_rect_make(area.x + 10, y, area.width - 20, 15);
        char line[96];
        if (p->pid == ctx->selected_proc_pid) {
            ude_fb_fill_rect(fb, row, (ude_color){44, 118, 178});
        } else if ((r & 1) == 0) {
            ude_fb_fill_rect(fb, row, (ude_color){26, 30, 38});
        }
        snprintf(line, sizeof(line), "%-5d %-5d %-7.7s %c   %3u.%u  %-7u %-4d %.16s",
                 (int)p->pid, (int)p->ppid, p->user_name, p->state_char,
                 (unsigned int)(p->cpu_pct_tenths / 10U),
                 (unsigned int)(p->cpu_pct_tenths % 10U),
                 (unsigned int)p->mem_kib, (int)p->priority, p->name);
        ude_fb_draw_text(fb, row.x + 2, row.y + 4, line, (ude_color){239, 240, 241}, 1, row);
        y += 16;
    }

    if (ctx->window != NULL && ctx->window->manager != NULL) {
        char win_line[128];
        size_t pos = 0;
        int wcount = 0;
        int n = snprintf(win_line, sizeof(win_line), "UDE Windows (in ude): ");
        if (n > 0) {
            pos = (size_t)n;
        }
        for (int i = 0; i < UDE_MAX_WINDOWS; i++) {
            const ude_window *w = &ctx->window->manager->windows[i];
            if (!w->in_use) {
                continue;
            }
            if (pos + 24 < sizeof(win_line)) {
                int wlen = snprintf(win_line + pos, sizeof(win_line) - pos, "%s%.18s",
                                    wcount > 0 ? ", " : "", w->title);
                if (wlen > 0) {
                    pos += (size_t)wlen;
                }
            }
            wcount++;
        }
        if (wcount == 0 && pos + 8 < sizeof(win_line)) {
            snprintf(win_line + pos, sizeof(win_line) - pos, "none");
        }
        ude_fb_draw_text(fb, area.x + 12, area.y + area.height - 28,
                         win_line, (ude_color){152, 162, 174}, 1, area);
    }

    if (ctx->status_banner[0] != '\0') {
        ude_fb_draw_text(fb, area.x + 12, area.y + area.height - 14,
                         ctx->status_banner, (ude_color){251, 191, 36}, 1, area);
    }
}

bool umon_ui_handle_processes_event(ude_rect area, const ude_event *ev, umon_context *ctx)
{
    if (ev == NULL || ctx == NULL) {
        return false;
    }
    if (ev->type == UDE_EVENT_MOUSE_DOWN && ev->data.mouse.button == UDE_MOUSE_BUTTON_LEFT) {
        int x = ev->data.mouse.x;
        int y = ev->data.mouse.y;
        int filtered[UMON_MAX_PROCS];
        int match_count;
        int ry;

        if (pt_in(x, y, proc_sort_cpu_rect(area))) {
            umon_process_sort(&ctx->processes, UMON_SORT_CPU);
            return true;
        }
        if (pt_in(x, y, proc_sort_mem_rect(area))) {
            umon_process_sort(&ctx->processes, UMON_SORT_MEM);
            return true;
        }
        if (pt_in(x, y, proc_end_rect(area))) {
            const umon_proc_info *sel = NULL;
            for (int si = 0; si < ctx->processes.count; si++) {
                if (ctx->processes.items[si].pid == ctx->selected_proc_pid) {
                    sel = &ctx->processes.items[si];
                    break;
                }
            }
            umon_process_terminate(sel, ctx->caller_uid, ctx->caller_is_admin,
                                   ctx->status_banner, sizeof(ctx->status_banner));
            ctx->selected_proc_index = -1;
            ctx->selected_proc_pid = -1;
            umon_process_update(&ctx->processes, ctx->sampler.interval_ms);
            return true;
        }
        match_count = umon_process_filter(&ctx->processes, ctx->proc_filter,
                                          filtered, UMON_MAX_PROCS);
        ry = area.y + 46;
        for (int r = ctx->proc_scroll; r < match_count && ry + 16 <= area.y + area.height - 18; r++) {
            ude_rect row = ude_rect_make(area.x + 10, ry, area.width - 20, 15);
            if (pt_in(x, y, row)) {
                ctx->selected_proc_index = filtered[r];
                ctx->selected_proc_pid = ctx->processes.items[filtered[r]].pid;
                ctx->status_banner[0] = '\0';
                return true;
            }
            ry += 16;
        }
    }
    if (ev->type == UDE_EVENT_KEY_DOWN) {
        int kc = ev->data.key.keycode;
        char ch = ev->data.key.character;
        if (kc == UDE_KEY_BACKSPACE) {
            size_t len = strlen(ctx->proc_filter);
            if (len > 0) {
                ctx->proc_filter[len - 1] = '\0';
                ctx->proc_scroll = 0;
                return true;
            }
        } else if (ch >= 32 && ch < 127) {
            size_t len = strlen(ctx->proc_filter);
            if (len + 1 < sizeof(ctx->proc_filter)) {
                ctx->proc_filter[len] = ch;
                ctx->proc_filter[len + 1] = '\0';
                ctx->proc_scroll = 0;
                return true;
            }
        }
    }
    return false;
}
