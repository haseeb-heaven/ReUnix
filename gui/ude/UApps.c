/* ReUnix project code; not part of original Research Unix V7.
 * Graphical userland applications for ReUnix UDE:
 * Application Manager, Calculator, System Monitor, Calendar & Clock, and V7 Command Browser. */

#include "ude/UApps.h"
#include "reunix/rtc_math.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ude/ude_catalog.h"
#include "ude/ude_desktop.h"
#include "ude/ude_font.h"
#include "ude/ude_platform.h"

static bool point_in_rect(int x, int y, ude_rect rect)
{
    return x >= rect.x && y >= rect.y && x < rect.x + rect.width && y < rect.y + rect.height;
}

/* -------------------------------------------------------------------------
 * 1. Application Manager (graphical app launcher grid with double-click)
 * ------------------------------------------------------------------------- */

static const ude_app_catalog_entry *app_catalog_entry(int index)
{
    return &ude_catalog_entries()[index];
}

typedef struct app_manager_state {
    bool in_use;
    int selected_index;
    int last_clicked_index;
    uint64_t last_click_ms;
    ude_app_launch_callback callback;
    void *callback_context;
} app_manager_state;

static app_manager_state app_mgr_state;

static ude_rect
app_tile_rect(ude_rect content_area, int index)
{
    int col = index % 4;
    int row = index / 4;
    return ude_rect_make(content_area.x + 16 + col * 112,
                         content_area.y + 42 + row * 94, 100, 82);
}

static void app_manager_draw(ude_window *window, ude_framebuffer *framebuffer, ude_rect content_area,
                 void *context)
{
    app_manager_state *state = (app_manager_state *)context;
    ude_rect launch_btn = ude_rect_make(content_area.x + content_area.width - 104,
                                        content_area.y + content_area.height - 34, 88, 24);
    (void)window;

    ude_fb_fill_rect(framebuffer, content_area, (ude_color){244, 246, 250});
    ude_fb_draw_text(framebuffer, content_area.x + 16, content_area.y + 14,
                     "Application Manager (Double-click any app to launch)",
                     (ude_color){28, 36, 48}, 1, content_area);

    for (int i = 0; i < ude_catalog_count(); i++) {
        ude_rect tile = app_tile_rect(content_area, i);
        const ude_app_catalog_entry *entry = app_catalog_entry(i);
        ude_rect badge = ude_rect_make(tile.x + 28, tile.y + 8, 44, 34);
        bool sel = (state->selected_index == i);

        ude_fb_fill_rect(framebuffer, tile,
                         sel ? (ude_color){208, 228, 248} : (ude_color){255, 255, 255});
        ude_fb_draw_outline(framebuffer, tile, sel ? 2 : 1,
                            sel ? (ude_color){42, 116, 176} : (ude_color){190, 200, 214});
        ude_fb_fill_rect(framebuffer, badge, entry->color);
        ude_fb_draw_text(framebuffer, badge.x + 12, badge.y + 12, entry->glyph,
                         (ude_color){255, 255, 255}, 1, badge);
        ude_fb_draw_text(framebuffer, tile.x + 8, tile.y + 48, entry->short_name,
                         (ude_color){24, 30, 40}, 1, tile);
        ude_fb_draw_text(framebuffer, tile.x + 8, tile.y + 64, entry->category,
                         (ude_color){110, 120, 134}, 1, tile);
    }

    ude_fb_fill_rect(framebuffer, launch_btn, (ude_color){42, 116, 176});
    ude_fb_draw_text(framebuffer, launch_btn.x + 18, launch_btn.y + 8, "Launch",
                     (ude_color){255, 255, 255}, 1, launch_btn);
}

static bool app_manager_event(ude_window *window, const ude_event *event, void *context)
{
    app_manager_state *state = (app_manager_state *)context;
    ude_rect content_area = ude_wm_window_content_area(window);
    ude_rect launch_btn = ude_rect_make(content_area.x + content_area.width - 104,
                                        content_area.y + content_area.height - 34, 88, 24);

    if (event->type == UDE_EVENT_MOUSE_DOWN && event->data.mouse.button == UDE_MOUSE_BUTTON_LEFT) {
        int x = event->data.mouse.x;
        int y = event->data.mouse.y;

        if (point_in_rect(x, y, launch_btn) && state->selected_index >= 0 &&
            state->selected_index < ude_catalog_count() && state->callback != NULL) {
            state->callback(state->callback_context,
                            (int)app_catalog_entry(state->selected_index)->action, NULL);
            return true;
        }

        for (int i = 0; i < ude_catalog_count(); i++) {
            if (point_in_rect(x, y, app_tile_rect(content_area, i))) {
                uint64_t now = ude_platform_ticks_milliseconds();
                bool dbl = (state->last_clicked_index == i &&
                            (now - state->last_click_ms) < 1500U);
                state->selected_index = i;
                state->last_clicked_index = i;
                state->last_click_ms = now;
                if (dbl && state->callback != NULL) {
                    state->callback(state->callback_context,
                                    (int)app_catalog_entry(i)->action, NULL);
                }
                return true;
            }
        }
        return true;
    }

    if (event->type == UDE_EVENT_KEY_DOWN && event->data.key.keycode == UDE_KEY_ENTER &&
        state->selected_index >= 0 && state->callback != NULL) {
        state->callback(state->callback_context,
                        (int)app_catalog_entry(state->selected_index)->action, NULL);
        return true;
    }
    return false;
}

static void app_manager_close(ude_window *window, void *context)
{
    (void)window;
    (void)context;
    app_mgr_state.in_use = false;
}

bool ude_app_open_manager(ude_window_manager *manager, ude_app_launch_callback callback, void *context)
{
    ude_window *existing = ude_wm_window_by_title(manager, "Unix - Apps");
    if (existing != NULL) {
        ude_wm_restore_window(manager, existing);
        ude_wm_focus_window(manager, existing);
        return true;
    }
    existing = ude_wm_create_window(manager, "Unix - Apps", ude_rect_make(180, 90, 480, 290),
                                    UDE_WINDOW_KIND_SYSTEM_INFORMATION);
    if (existing == NULL) {
        return false;
    }
    memset(&app_mgr_state, 0, sizeof(app_mgr_state));
    app_mgr_state.in_use = true;
    app_mgr_state.last_clicked_index = -1;
    app_mgr_state.callback = callback;
    app_mgr_state.callback_context = context;
    existing->draw = app_manager_draw;
    existing->handle_event = app_manager_event;
    existing->close = app_manager_close;
    existing->application_context = &app_mgr_state;
    return true;
}

/* -------------------------------------------------------------------------
 * 2. GUI Calculator
 * ------------------------------------------------------------------------- */

typedef struct calc_state {
    bool in_use;
    int32_t accumulator;
    int32_t current;
    char pending_op;
    bool fresh_entry;
    bool error;
} calc_state;

static calc_state calculator_state;

static const char *const calc_buttons[16] = {
    "7", "8", "9", "/",
    "4", "5", "6", "*",
    "1", "2", "3", "-",
    "C", "0", "=", "+"
};

static ude_rect
calc_btn_rect(ude_rect content_area, int index)
{
    int col = index % 4;
    int row = index / 4;
    int bw = (content_area.width - 42) / 4;
    int bh = (content_area.height - 82) / 4;
    if (bw < 40) {
        bw = 40;
    }
    if (bh < 28) {
        bh = 28;
    }
    return ude_rect_make(content_area.x + 12 + col * (bw + 6),
                         content_area.y + 52 + row * (bh + 6), bw, bh);
}

static void calc_apply_op(calc_state *c, char op)
{
    if (c->pending_op == '\0') {
        c->accumulator = c->current;
    } else if (c->pending_op == '+') {
        c->accumulator += c->current;
    } else if (c->pending_op == '-') {
        c->accumulator -= c->current;
    } else if (c->pending_op == '*') {
        c->accumulator *= c->current;
    } else if (c->pending_op == '/') {
        if (c->current == 0) {
            c->error = true;
            return;
        }
        c->accumulator /= c->current;
    }
    c->current = c->accumulator;
    c->pending_op = (op == '=') ? '\0' : op;
    c->fresh_entry = true;
}

static void calc_press(calc_state *c, char key)
{
    if (key == 'C' || key == 'c') {
        c->accumulator = 0;
        c->current = 0;
        c->pending_op = '\0';
        c->fresh_entry = true;
        c->error = false;
        return;
    }
    if (c->error) {
        return;
    }
    if (key >= '0' && key <= '9') {
        if (c->fresh_entry) {
            c->current = key - '0';
            c->fresh_entry = false;
        } else if (c->current < 100000000L) {
            c->current = c->current * 10 + (key - '0');
        }
        return;
    }
    if (key == '+' || key == '-' || key == '*' || key == '/' || key == '=') {
        calc_apply_op(c, key);
    }
}

static void calc_draw(ude_window *window, ude_framebuffer *framebuffer, ude_rect content_area, void *context)
{
    calc_state *c = (calc_state *)context;
    ude_rect display = ude_rect_make(content_area.x + 12, content_area.y + 10,
                                     content_area.width - 24, 32);
    char text[40];
    (void)window;

    ude_fb_fill_rect(framebuffer, content_area, (ude_color){238, 241, 246});
    ude_fb_fill_rect(framebuffer, display, (ude_color){255, 255, 255});
    ude_fb_draw_outline(framebuffer, display, 1, (ude_color){140, 152, 168});

    if (c->error) {
        snprintf(text, sizeof(text), "Error");
    } else {
        snprintf(text, sizeof(text), "%ld", (long)c->current);
    }
    ude_fb_draw_text(framebuffer, display.x + 10, display.y + 10, text,
                     (ude_color){20, 28, 38}, 1, display);

    for (int i = 0; i < 16; i++) {
        ude_rect b = calc_btn_rect(content_area, i);
        bool is_op = (i % 4 == 3 || i == 14);
        ude_fb_fill_rect(framebuffer, b,
                         is_op ? (ude_color){42, 116, 176} : (ude_color){216, 224, 236});
        ude_fb_draw_outline(framebuffer, b, 1, (ude_color){120, 134, 150});
        ude_fb_draw_text(framebuffer, b.x + (b.width - 8) / 2, b.y + (b.height - 10) / 2,
                         calc_buttons[i],
                         is_op ? (ude_color){255, 255, 255} : (ude_color){24, 32, 44}, 1, b);
    }
}

static bool calc_event(ude_window *window, const ude_event *event, void *context)
{
    calc_state *c = (calc_state *)context;
    ude_rect content_area = ude_wm_window_content_area(window);

    if (event->type == UDE_EVENT_MOUSE_DOWN && event->data.mouse.button == UDE_MOUSE_BUTTON_LEFT) {
        for (int i = 0; i < 16; i++) {
            if (point_in_rect(event->data.mouse.x, event->data.mouse.y,
                              calc_btn_rect(content_area, i))) {
                calc_press(c, calc_buttons[i][0]);
                return true;
            }
        }
        return true;
    }
    if (event->type == UDE_EVENT_KEY_DOWN) {
        char ch = event->data.key.character;
        if (event->data.key.keycode == UDE_KEY_ENTER) {
            ch = '=';
        }
        calc_press(c, ch);
        return true;
    }
    return false;
}

static void calc_close(ude_window *window, void *context)
{
    (void)window;
    (void)context;
    calculator_state.in_use = false;
}

bool ude_app_open_calculator(ude_window_manager *manager)
{
    ude_window *existing = ude_wm_window_by_title(manager, "Unix - Calculator");
    if (existing != NULL) {
        ude_wm_restore_window(manager, existing);
        ude_wm_focus_window(manager, existing);
        return true;
    }
    existing = ude_wm_create_window(manager, "Unix - Calculator", ude_rect_make(420, 140, 244, 254),
                                    UDE_WINDOW_KIND_SYSTEM_INFORMATION);
    if (existing == NULL) {
        return false;
    }
    memset(&calculator_state, 0, sizeof(calculator_state));
    calculator_state.in_use = true;
    calculator_state.fresh_entry = true;
    existing->draw = calc_draw;
    existing->handle_event = calc_event;
    existing->close = calc_close;
    existing->application_context = &calculator_state;
    return true;
}

/* -------------------------------------------------------------------------
 * 3. GUI System Monitor
 * ------------------------------------------------------------------------- */

typedef struct sysmon_state {
    char user[32];
    int width;
    int height;
    ude_window_manager *wm;
} sysmon_state;

static sysmon_state sysmon_ctx;

static void sysmon_draw(ude_window *window, ude_framebuffer *framebuffer, ude_rect content_area, void *context)
{
    sysmon_state *s = (sysmon_state *)context;
    ude_system_information info;
    char buf[128];
    int bar_w = content_area.width - 40;
    (void)window;

    ude_platform_get_system_information(&info);
    ude_fb_fill_rect(framebuffer, content_area, (ude_color){244, 246, 250});
    ude_fb_draw_text(framebuffer, content_area.x + 16, content_area.y + 14,
                     "ReUnix System Monitor", (ude_color){42, 116, 176}, 1, content_area);

    snprintf(buf, sizeof(buf), "Kernel: Thompson-Ritchie V7 (%s %s)", info.system_name, info.machine);
    ude_fb_draw_text(framebuffer, content_area.x + 16, content_area.y + 40, buf,
                     (ude_color){28, 34, 44}, 1, content_area);

    snprintf(buf, sizeof(buf), "Active User: %s   Open Windows: %d",
             s->user, ude_wm_visible_window_count(s->wm));
    ude_fb_draw_text(framebuffer, content_area.x + 16, content_area.y + 62, buf,
                     (ude_color){28, 34, 44}, 1, content_area);

    snprintf(buf, sizeof(buf), "Framebuffer: %dx%dx32 (LFB 0x80000000)", s->width, s->height);
    ude_fb_draw_text(framebuffer, content_area.x + 16, content_area.y + 84, buf,
                     (ude_color){28, 34, 44}, 1, content_area);

    if (info.memory_stats_available && info.total_memory_bytes > 0ULL) {
        uint32_t det_mib = (uint32_t)(info.detected_memory_bytes >> 20);
        uint32_t use_mib = (uint32_t)(info.total_memory_bytes >> 20);
        uint32_t used_mib = (uint32_t)(info.used_memory_bytes >> 20);
        uint32_t free_mib = (uint32_t)(info.free_memory_bytes >> 20);
        uint32_t res_mib = (uint32_t)(info.reserved_memory_bytes >> 20);
        uint32_t total_k = (uint32_t)(info.total_memory_bytes >> 10);
        uint32_t used_k = (uint32_t)(info.used_memory_bytes >> 10);
        int fill_w = 0;

        snprintf(buf, sizeof(buf), "RAM: Detected %u MiB | Usable %u MiB", det_mib, use_mib);
        ude_fb_draw_text(framebuffer, content_area.x + 16, content_area.y + 106, buf,
                         (ude_color){60, 70, 84}, 1, content_area);
        snprintf(buf, sizeof(buf), "Used %u MiB | Free %u MiB | Reserved %u MiB",
                 used_mib, free_mib, res_mib);
        ude_fb_draw_text(framebuffer, content_area.x + 16, content_area.y + 122, buf,
                         (ude_color){60, 70, 84}, 1, content_area);
        if (total_k > 0U) {
            fill_w = (int)((used_k * (uint32_t)bar_w) / total_k);
            if (fill_w > bar_w) {
                fill_w = bar_w;
            }
        }
        ude_fb_fill_rect(framebuffer,
                         ude_rect_make(content_area.x + 16, content_area.y + 140, bar_w, 16),
                         (ude_color){216, 224, 236});
        if (fill_w > 0) {
            ude_fb_fill_rect(framebuffer,
                             ude_rect_make(content_area.x + 16, content_area.y + 140, fill_w, 16),
                             (ude_color){34, 197, 94});
        }
        ude_fb_draw_outline(framebuffer,
                            ude_rect_make(content_area.x + 16, content_area.y + 140, bar_w, 16), 1,
                            (ude_color){110, 124, 140});
    } else {
        ude_fb_draw_text(framebuffer, content_area.x + 16, content_area.y + 112,
                         "Physical Memory: Unavailable", (ude_color){180, 60, 60}, 1,
                         content_area);
    }
}

bool ude_app_open_sysmon(ude_window_manager *manager, const char *active_user,
                    int display_width, int display_height)
{
    ude_window *existing = ude_wm_window_by_title(manager, "Unix - Monitor");
    if (existing != NULL) {
        ude_wm_restore_window(manager, existing);
        ude_wm_focus_window(manager, existing);
        return true;
    }
    existing = ude_wm_create_window(manager, "Unix - Monitor", ude_rect_make(260, 140, 400, 200),
                                    UDE_WINDOW_KIND_SYSTEM_INFORMATION);
    if (existing == NULL) {
        return false;
    }
    snprintf(sysmon_ctx.user, sizeof(sysmon_ctx.user), "%s",
             active_user != NULL ? active_user : "root");
    sysmon_ctx.width = display_width;
    sysmon_ctx.height = display_height;
    sysmon_ctx.wm = manager;
    existing->draw = sysmon_draw;
    existing->application_context = &sysmon_ctx;
    return true;
}

/* -------------------------------------------------------------------------
 * 4. GUI Calendar & Clock
 * ------------------------------------------------------------------------- */

static bool *calendar_clock_24h = NULL;

static void calendar_draw(ude_window *window, ude_framebuffer *framebuffer, ude_rect content_area,
              void *context)
{
    char time_buf[32];
    char date_buf[48];
    uint32_t utc = 0U;
    bool rtc_valid = false;
    int tz = ude_platform_get_tz_offset();
    struct reunix_calendar_time cal;
    ude_rect toggle_btn = ude_rect_make(content_area.x + 16, content_area.y + 196, 128, 24);
    ude_rect tz_btn = ude_rect_make(content_area.x + 150, content_area.y + 196, 124, 24);
    (void)window;
    (void)context;

    ude_fb_fill_rect(framebuffer, content_area, (ude_color){246, 248, 252});
    ude_platform_format_clock(time_buf, sizeof(time_buf));
    (void)ude_platform_get_time_info(&utc, &rtc_valid);
    reunix_epoch_to_calendar(utc, tz, &cal);

    ude_fb_draw_text(framebuffer, content_area.x + 16, content_area.y + 12,
                     "ReUnix Clock & Calendar", (ude_color){42, 116, 176}, 1, content_area);
    ude_fb_draw_text(framebuffer, content_area.x + 16, content_area.y + 30,
                     time_buf, (ude_color){20, 26, 36}, 2, content_area);

    if (rtc_valid) {
        snprintf(date_buf, sizeof(date_buf), "%04d-%02d-%02d (%s)", cal.year, cal.month, cal.day,
                 tz == 330 ? "UTC+05:30" : "UTC");
    } else {
        snprintf(date_buf, sizeof(date_buf), "CMOS RTC Unavailable");
    }
    ude_fb_draw_text(framebuffer, content_area.x + 16, content_area.y + 52,
                     date_buf, (ude_color){72, 84, 102}, 1, content_area);

    ude_fb_draw_text(framebuffer, content_area.x + 16, content_area.y + 72,
                     "Su Mo Tu We Th Fr Sa", (ude_color){42, 116, 176}, 1, content_area);
    if (rtc_valid) {
        struct reunix_calendar_time first_day;
        uint32_t first_epoch = 0U;
        (void)reunix_rtc_validate_and_to_epoch(cal.year, cal.month, 1, 12, 0, 0, &first_epoch);
        reunix_epoch_to_calendar(first_epoch, 0, &first_day);
        int mdays = reunix_days_in_month(cal.year, cal.month);
        int col = first_day.weekday;
        int row = 0;
        for (int d = 1; d <= mdays && row < 6; d++) {
            char dstr[4];
            int dx = content_area.x + 16 + col * 18;
            int dy = content_area.y + 90 + row * 17;
            snprintf(dstr, sizeof(dstr), "%2d", d);
            if (d == cal.day) {
                ude_fb_fill_rect(framebuffer, ude_rect_make(dx - 2, dy - 2, 16, 13),
                                 (ude_color){56, 189, 248});
            }
            ude_fb_draw_text(framebuffer, dx, dy, dstr, (ude_color){28, 34, 44}, 1, content_area);
            col++;
            if (col >= 7) {
                col = 0;
                row++;
            }
        }
    }

    ude_fb_fill_rect(framebuffer, toggle_btn, (ude_color){216, 224, 236});
    ude_fb_draw_outline(framebuffer, toggle_btn, 1, (ude_color){120, 134, 150});
    ude_fb_draw_text(framebuffer, toggle_btn.x + 8, toggle_btn.y + 8,
                     (calendar_clock_24h != NULL && *calendar_clock_24h) ? "12-Hour" : "24-Hour",
                     (ude_color){24, 30, 42}, 1, toggle_btn);

    ude_fb_fill_rect(framebuffer, tz_btn, (ude_color){216, 224, 236});
    ude_fb_draw_outline(framebuffer, tz_btn, 1, (ude_color){120, 134, 150});
    ude_fb_draw_text(framebuffer, tz_btn.x + 8, tz_btn.y + 8,
                     tz == 330 ? "TZ: UTC+05:30" : "TZ: UTC", (ude_color){24, 30, 42}, 1,
                     tz_btn);
}

static bool calendar_event(ude_window *window, const ude_event *event, void *context)
{
    ude_rect content_area = ude_wm_window_content_area(window);
    ude_rect toggle_btn = ude_rect_make(content_area.x + 16, content_area.y + 196, 128, 24);
    ude_rect tz_btn = ude_rect_make(content_area.x + 150, content_area.y + 196, 124, 24);
    (void)context;

    if (event->type == UDE_EVENT_MOUSE_DOWN && event->data.mouse.button == UDE_MOUSE_BUTTON_LEFT) {
        if (point_in_rect(event->data.mouse.x, event->data.mouse.y, toggle_btn)) {
            if (calendar_clock_24h != NULL) {
                *calendar_clock_24h = !(*calendar_clock_24h);
            }
            return true;
        }
        if (point_in_rect(event->data.mouse.x, event->data.mouse.y, tz_btn)) {
            int cur = ude_platform_get_tz_offset();
            ude_platform_set_tz_offset(cur == 330 ? 0 : 330);
            return true;
        }
    }
    return false;
}

bool ude_app_open_calendar(ude_window_manager *manager, bool *clock_24h_flag)
{
    ude_window *existing = ude_wm_window_by_title(manager, "Unix - Calendar");
    calendar_clock_24h = clock_24h_flag;
    if (existing != NULL) {
        ude_wm_restore_window(manager, existing);
        ude_wm_focus_window(manager, existing);
        return true;
    }
    existing = ude_wm_create_window(manager, "Unix - Calendar", ude_rect_make(360, 150, 290, 256),
                                    UDE_WINDOW_KIND_SYSTEM_INFORMATION);
    if (existing == NULL) {
        return false;
    }
    existing->draw = calendar_draw;
    existing->handle_event = calendar_event;
    return true;
}

/* -------------------------------------------------------------------------
 * 5. GUI V7 Utilities (Native C implementations, no /usr/bin exec)
 * ------------------------------------------------------------------------- */

typedef struct cmd_browser_state {
    ude_directory_entry entries[64];
    int count;
    int selected;
    int scroll;
    char dir[32];
    char output[512];
    ude_app_launch_callback callback;
    void *callback_context;
} cmd_browser_state;

static cmd_browser_state cmd_browser;

static void cmd_browser_run_selected(void)
{
    const char *name;

    if (cmd_browser.count <= 0 || cmd_browser.selected < 0 ||
        cmd_browser.selected >= cmd_browser.count) {
        snprintf(cmd_browser.output, sizeof(cmd_browser.output), "Select a utility to run.");
        return;
    }
    name = cmd_browser.entries[cmd_browser.selected].name;
    if (strcmp(name, "uname") == 0) {
        snprintf(cmd_browser.output, sizeof(cmd_browser.output),
                 "ReUnix IA-32\nPlatform: %s\nUserland: Research Unix V7",
                 ude_platform_name());
    } else if (strcmp(name, "date") == 0) {
        char clk[32];
        int tz = ude_platform_get_tz_offset();
        ude_platform_format_clock(clk, sizeof(clk));
        snprintf(cmd_browser.output, sizeof(cmd_browser.output),
                 "Time: %s\nTZ offset: %+d min", clk, tz);
    } else if (strcmp(name, "mem") == 0) {
        ude_system_information sinfo;
        if (ude_platform_get_system_information(&sinfo) && sinfo.memory_stats_available) {
            snprintf(cmd_browser.output, sizeof(cmd_browser.output),
                     "Total: %lu MiB\nUsed: %lu MiB\nFree: %lu MiB",
                     (unsigned long)(sinfo.total_memory_bytes >> 20),
                     (unsigned long)(sinfo.used_memory_bytes >> 20),
                     (unsigned long)(sinfo.free_memory_bytes >> 20));
        } else {
            snprintf(cmd_browser.output, sizeof(cmd_browser.output), "Memory telemetry unavailable.");
        }
    } else if (strcmp(name, "pwd") == 0) {
        char cwd[128];
        if (ude_platform_get_working_directory(cwd, sizeof(cwd))) {
            snprintf(cmd_browser.output, sizeof(cmd_browser.output), "%s", cwd);
        } else {
            snprintf(cmd_browser.output, sizeof(cmd_browser.output), "/");
        }
    } else if (strcmp(name, "cal") == 0) {
        uint32_t epoch = 0U;
        bool valid = false;
        struct reunix_calendar_time cal;
        if (ude_platform_get_time_info(&epoch, &valid) && valid) {
            reunix_epoch_to_calendar(epoch, ude_platform_get_tz_offset(), &cal);
            snprintf(cmd_browser.output, sizeof(cmd_browser.output),
                     "Date: %04d-%02d-%02d\nTime: %02d:%02d:%02d",
                     cal.year, cal.month, cal.day, cal.hour, cal.minute, cal.second);
        } else {
            snprintf(cmd_browser.output, sizeof(cmd_browser.output), "RTC unavailable");
        }
    } else if (strcmp(name, "ls") == 0) {
        ude_directory_entry items[12];
        char cwd[128];
        char err[UDE_ERROR_CAPACITY];
        int n;
        size_t pos = 0;
        if (!ude_platform_get_working_directory(cwd, sizeof(cwd))) {
            snprintf(cwd, sizeof(cwd), "/");
        }
        n = ude_platform_list_directory(cwd, items, 12, err, sizeof(err));
        if (n <= 0) {
            snprintf(cmd_browser.output, sizeof(cmd_browser.output), "ls %s: empty", cwd);
        } else {
            pos = (size_t)snprintf(cmd_browser.output, sizeof(cmd_browser.output), "%s:\n", cwd);
            for (int i = 0; i < n && pos + 24 < sizeof(cmd_browser.output); i++) {
                pos += (size_t)snprintf(cmd_browser.output + pos,
                                        sizeof(cmd_browser.output) - pos,
                                        "%s%s\n", items[i].name,
                                        items[i].is_directory ? "/" : "");
            }
        }
    } else if (strcmp(name, "whoami") == 0) {
        ude_system_information sinfo;
        if (ude_platform_get_system_information(&sinfo)) {
            snprintf(cmd_browser.output, sizeof(cmd_browser.output), "%s (uid %u)",
                     sinfo.login_name, (unsigned int)sinfo.user_identifier);
        } else {
            snprintf(cmd_browser.output, sizeof(cmd_browser.output), "root");
        }
    } else if (strcmp(name, "wc") == 0) {
        char buf[512];
        size_t len = 0;
        char err[UDE_ERROR_CAPACITY];
        if (ude_platform_read_file("/etc/motd", buf, sizeof(buf) - 1U, &len, err, sizeof(err))) {
            int lines = 0, words = 0, in_w = 0;
            for (size_t i = 0; i < len; i++) {
                if (buf[i] == '\n') lines++;
                if (buf[i] == ' ' || buf[i] == '\n' || buf[i] == '\t') in_w = 0;
                else if (!in_w) { in_w = 1; words++; }
            }
            snprintf(cmd_browser.output, sizeof(cmd_browser.output),
                     "/etc/motd:\n%d lines  %d words  %lu bytes",
                     lines, words, (unsigned long)len);
        } else {
            snprintf(cmd_browser.output, sizeof(cmd_browser.output), "wc /etc/motd: %s", err);
        }
    } else if (strcmp(name, "cat") == 0) {
        char buf[384];
        size_t len = 0;
        char err[UDE_ERROR_CAPACITY];
        if (ude_platform_read_file("/etc/motd", buf, sizeof(buf) - 1U, &len, err, sizeof(err))) {
            buf[len] = '\0';
            snprintf(cmd_browser.output, sizeof(cmd_browser.output), "%s", buf);
        } else {
            snprintf(cmd_browser.output, sizeof(cmd_browser.output), "cat /etc/motd: %s", err);
        }
    } else if (strcmp(name, "tz") == 0) {
        int off = ude_platform_get_tz_offset();
        snprintf(cmd_browser.output, sizeof(cmd_browser.output),
                 "Timezone offset: %+d minutes\n(UTC%+03d:%02d)",
                 off, off / 60, (off < 0 ? -off : off) % 60);
    } else if (strcmp(name, "env") == 0) {
        char cwd[128];
        if (!ude_platform_get_working_directory(cwd, sizeof(cwd))) {
            snprintf(cwd, sizeof(cwd), "/");
        }
        snprintf(cmd_browser.output, sizeof(cmd_browser.output),
                 "OS=%s\nPWD=%s\nTRASH=%s",
                 ude_platform_name(), cwd, ude_trash_get_directory());
    } else if (strcmp(name, "trash") == 0) {
        ude_directory_entry items[16];
        char err[UDE_ERROR_CAPACITY];
        int n = ude_platform_list_directory(ude_trash_get_directory(), items, 16, err, sizeof(err));
        snprintf(cmd_browser.output, sizeof(cmd_browser.output),
                 "Trash dir: %s\nItems: %d",
                 ude_trash_get_directory(), n > 0 ? n : 0);
    } else {
        snprintf(cmd_browser.output, sizeof(cmd_browser.output), "Utility: %s", name);
    }
}

static void cmd_browser_load(const char *group)
{
    static const char *core_utils[8] = {"uname", "date", "cal", "pwd", "ls", "whoami", "wc", "cat"};
    static const char *sys_utils[4] = {"mem", "tz", "env", "trash"};
    const char *const *list = (strcmp(group, "system") == 0) ? sys_utils : core_utils;
    int count = (strcmp(group, "system") == 0) ? 4 : 8;

    snprintf(cmd_browser.dir, sizeof(cmd_browser.dir), "%s", group);
    cmd_browser.count = count;
    for (int i = 0; i < count; i++) {
        snprintf(cmd_browser.entries[i].name, sizeof(cmd_browser.entries[i].name), "%s", list[i]);
        cmd_browser.entries[i].is_directory = false;
    }
    cmd_browser.selected = 0;
    cmd_browser.scroll = 0;
    cmd_browser_run_selected();
}

static void cmd_browser_draw(ude_window *window, ude_framebuffer *framebuffer, ude_rect content_area,
                 void *context)
{
    cmd_browser_state *s = (cmd_browser_state *)context;
    ude_rect core_btn = ude_rect_make(content_area.x + 8, content_area.y + 8, 72, 22);
    ude_rect sys_btn = ude_rect_make(content_area.x + 86, content_area.y + 8, 78, 22);
    ude_rect term_btn = ude_rect_make(content_area.x + content_area.width - 84, content_area.y + 8, 76, 22);
    int list_w = (content_area.width - 24) / 2;
    ude_rect list_area = ude_rect_make(content_area.x + 8, content_area.y + 36,
                                       list_w, content_area.height - 44);
    ude_rect out_area = ude_rect_make(list_area.x + list_w + 8, content_area.y + 36,
                                      content_area.width - list_w - 24, content_area.height - 44);
    int rows = list_area.height / 18;
    int out_y = out_area.y + 8;
    const char *p;
    bool is_sys = (strcmp(s->dir, "system") == 0);
    (void)window;

    ude_fb_fill_rect(framebuffer, content_area, (ude_color){35, 38, 41});

    ude_fb_fill_rect(framebuffer, core_btn, (ude_color){49, 54, 59});
    ude_fb_draw_outline(framebuffer, core_btn, 1,
                        !is_sys ? (ude_color){61, 174, 233} : (ude_color){88, 96, 104});
    ude_fb_draw_text(framebuffer, core_btn.x + 14, core_btn.y + 6, "Core",
                     (ude_color){239, 240, 241}, 1, core_btn);

    ude_fb_fill_rect(framebuffer, sys_btn, (ude_color){49, 54, 59});
    ude_fb_draw_outline(framebuffer, sys_btn, 1,
                        is_sys ? (ude_color){61, 174, 233} : (ude_color){88, 96, 104});
    ude_fb_draw_text(framebuffer, sys_btn.x + 12, sys_btn.y + 6, "System",
                     (ude_color){239, 240, 241}, 1, sys_btn);

    ude_fb_fill_rect(framebuffer, term_btn, (ude_color){41, 128, 185});
    ude_fb_draw_text(framebuffer, term_btn.x + 8, term_btn.y + 6, "Terminal",
                     (ude_color){252, 252, 252}, 1, term_btn);

    ude_fb_fill_rect(framebuffer, list_area, (ude_color){27, 30, 32});
    ude_fb_draw_outline(framebuffer, list_area, 1, (ude_color){58, 64, 70});

    for (int r = 0; r < rows && s->scroll + r < s->count; r++) {
        int idx = s->scroll + r;
        ude_rect row = ude_rect_make(list_area.x + 2, list_area.y + 2 + r * 18,
                                     list_area.width - 4, 18);
        if (idx == s->selected) {
            ude_fb_fill_rect(framebuffer, row, (ude_color){41, 128, 185});
        }
        ude_fb_draw_text(framebuffer, row.x + 6, row.y + 4, s->entries[idx].name,
                         (ude_color){239, 240, 241}, 1, row);
    }

    ude_fb_fill_rect(framebuffer, out_area, (ude_color){27, 30, 32});
    ude_fb_draw_outline(framebuffer, out_area, 1, (ude_color){58, 64, 70});
    p = s->output;
    while (*p != '\0' && out_y < out_area.y + out_area.height - 14) {
        const char *nl = strchr(p, '\n');
        char line[64];
        size_t len = nl != NULL ? (size_t)(nl - p) : strlen(p);
        if (len >= sizeof(line)) {
            len = sizeof(line) - 1;
        }
        memcpy(line, p, len);
        line[len] = '\0';
        ude_fb_draw_text(framebuffer, out_area.x + 8, out_y, line,
                         (ude_color){239, 240, 241}, 1, out_area);
        out_y += 16;
        if (nl == NULL) {
            break;
        }
        p = nl + 1;
    }
}

static bool cmd_browser_event(ude_window *window, const ude_event *event, void *context)
{
    cmd_browser_state *s = (cmd_browser_state *)context;
    ude_rect content_area = ude_wm_window_content_area(window);
    ude_rect core_btn = ude_rect_make(content_area.x + 8, content_area.y + 8, 72, 22);
    ude_rect sys_btn = ude_rect_make(content_area.x + 86, content_area.y + 8, 78, 22);
    ude_rect term_btn = ude_rect_make(content_area.x + content_area.width - 84, content_area.y + 8, 76, 22);
    int list_w = (content_area.width - 24) / 2;
    ude_rect list_area = ude_rect_make(content_area.x + 8, content_area.y + 36,
                                       list_w, content_area.height - 44);

    if (event->type == UDE_EVENT_MOUSE_DOWN && event->data.mouse.button == UDE_MOUSE_BUTTON_LEFT) {
        int x = event->data.mouse.x;
        int y = event->data.mouse.y;
        if (point_in_rect(x, y, core_btn)) {
            cmd_browser_load("core");
            return true;
        }
        if (point_in_rect(x, y, sys_btn)) {
            cmd_browser_load("system");
            return true;
        }
        if (point_in_rect(x, y, term_btn)) {
            if (s->callback != NULL) {
                s->callback(s->callback_context, UDE_DESKTOP_ACTION_LAUNCH_TERMINAL, NULL);
            }
            return true;
        }
        if (point_in_rect(x, y, list_area)) {
            int row = (y - (list_area.y + 2)) / 18;
            int idx = s->scroll + row;
            if (idx >= 0 && idx < s->count) {
                s->selected = idx;
                cmd_browser_run_selected();
            }
            return true;
        }
        return true;
    }
    if (event->type == UDE_EVENT_KEY_DOWN) {
        if (event->data.key.keycode == UDE_KEY_DOWN && s->selected + 1 < s->count) {
            s->selected++;
            cmd_browser_run_selected();
            return true;
        }
        if (event->data.key.keycode == UDE_KEY_UP && s->selected > 0) {
            s->selected--;
            cmd_browser_run_selected();
            return true;
        }
        if (event->data.key.keycode == UDE_KEY_ENTER) {
            cmd_browser_run_selected();
            return true;
        }
    }
    return false;
}

bool ude_app_open_cmd_browser(ude_window_manager *manager, ude_app_launch_callback callback,
                         void *context)
{
    ude_window *existing = ude_wm_window_by_title(manager, "Unix - Utilities");
    if (existing != NULL) {
        ude_wm_restore_window(manager, existing);
        ude_wm_focus_window(manager, existing);
        return true;
    }
    existing = ude_wm_create_window(manager, "Unix - Utilities", ude_rect_make(240, 100, 440, 320),
                                    UDE_WINDOW_KIND_SYSTEM_INFORMATION);
    if (existing == NULL) {
        return false;
    }
    memset(&cmd_browser, 0, sizeof(cmd_browser));
    cmd_browser.callback = callback;
    cmd_browser.callback_context = context;
    cmd_browser_load("builtin");
    existing->draw = cmd_browser_draw;
    existing->handle_event = cmd_browser_event;
    existing->application_context = &cmd_browser;
    return true;
}

/* -------------------------------------------------------------------------
 * 6. Unix Image Viewer (P6 PPM + binary/image metadata preview)
 * ------------------------------------------------------------------------- */

typedef struct image_viewer_state {
    char path[UDE_PATH_CAPACITY];
    char raw_data[32768];
    size_t raw_length;
    int img_width;
    int img_height;
    size_t pixel_offset;
    bool is_ppm;
} image_viewer_state;

static image_viewer_state viewer_state;

static size_t parse_ppm_uint(const char *buf, size_t len, size_t *pos, int *out_val)
{
    size_t i = *pos;
    int val = 0;
    while (i < len && (buf[i] == ' ' || buf[i] == '\n' || buf[i] == '\r' || buf[i] == '\t')) {
        i++;
    }
    if (i < len && buf[i] == '#') {
        while (i < len && buf[i] != '\n') {
            i++;
        }
        while (i < len && (buf[i] == ' ' || buf[i] == '\n' || buf[i] == '\r' || buf[i] == '\t')) {
            i++;
        }
    }
    while (i < len && buf[i] >= '0' && buf[i] <= '9') {
        val = val * 10 + (buf[i] - '0');
        i++;
    }
    *pos = i;
    *out_val = val;
    return i;
}

static void viewer_draw(ude_window *window, ude_framebuffer *framebuffer, ude_rect content_area, void *context)
{
    image_viewer_state *v = (image_viewer_state *)context;
    char info[128];
    (void)window;

    ude_fb_fill_rect(framebuffer, content_area, (ude_color){28, 34, 46});
    snprintf(info, sizeof(info), "Unix - Viewer: %s (%u bytes)", v->path,
             (unsigned int)v->raw_length);
    ude_fb_draw_text(framebuffer, content_area.x + 10, content_area.y + 8, info,
                     (ude_color){236, 242, 250}, 1, content_area);

    if (v->is_ppm && v->img_width > 0 && v->img_height > 0) {
        int draw_w = content_area.width - 20;
        int draw_h = content_area.height - 36;
        int ox = content_area.x + 10;
        int oy = content_area.y + 28;
        if (draw_w > v->img_width) {
            draw_w = v->img_width;
        }
        if (draw_h > v->img_height) {
            draw_h = v->img_height;
        }
        for (int dy = 0; dy < draw_h; dy++) {
            int sy = (dy * v->img_height) / draw_h;
            for (int dx = 0; dx < draw_w; dx++) {
                int sx = (dx * v->img_width) / draw_w;
                size_t p = v->pixel_offset + (size_t)(sy * v->img_width + sx) * 3U;
                if (p + 2U < v->raw_length) {
                    ude_fb_put_pixel(framebuffer, ox + dx, oy + dy,
                                     (ude_color){(uint8_t)v->raw_data[p],
                                                 (uint8_t)v->raw_data[p + 1U],
                                                 (uint8_t)v->raw_data[p + 2U]});
                }
            }
        }
        return;
    }

    ude_fb_draw_text(framebuffer, content_area.x + 10, content_area.y + 34,
                     "Image format preview requires uncompressed P6 PPM.",
                     (ude_color){180, 192, 210}, 1, content_area);
}

bool ude_app_open_image_viewer(ude_window_manager *manager, const char *image_path)
{
    char err[UDE_ERROR_CAPACITY];
    ude_window *existing = ude_wm_window_by_title(manager, "Unix - Viewer");

    memset(&viewer_state, 0, sizeof(viewer_state));
    snprintf(viewer_state.path, sizeof(viewer_state.path), "%s",
             image_path != NULL ? image_path : "");
    if (image_path != NULL &&
        ude_platform_read_file(image_path, viewer_state.raw_data, sizeof(viewer_state.raw_data),
                               &viewer_state.raw_length, err, sizeof(err))) {
        if (viewer_state.raw_length > 6 && viewer_state.raw_data[0] == 'P' &&
            viewer_state.raw_data[1] == '6') {
            size_t pos = 2;
            int maxval = 0;
            parse_ppm_uint(viewer_state.raw_data, viewer_state.raw_length, &pos,
                           &viewer_state.img_width);
            parse_ppm_uint(viewer_state.raw_data, viewer_state.raw_length, &pos,
                           &viewer_state.img_height);
            parse_ppm_uint(viewer_state.raw_data, viewer_state.raw_length, &pos, &maxval);
            if (pos < viewer_state.raw_length && maxval > 0) {
                viewer_state.pixel_offset = pos + 1U;
                viewer_state.is_ppm = true;
            }
        }
    }

    if (existing != NULL) {
        ude_wm_restore_window(manager, existing);
        ude_wm_focus_window(manager, existing);
        return true;
    }
    existing = ude_wm_create_window(manager, "Unix - Viewer", ude_rect_make(240, 110, 440, 320),
                                    UDE_WINDOW_KIND_SYSTEM_INFORMATION);
    if (existing == NULL) {
        return false;
    }
    existing->draw = viewer_draw;
    existing->application_context = &viewer_state;
    return true;
}

/* -------------------------------------------------------------------------
 * 7. Recycle Bin / Trash Manager (Unix - Trash)
 * ------------------------------------------------------------------------- */
typedef struct trash_state {
    char trash_dir[UDE_PATH_CAPACITY];
    char restore_dir[UDE_PATH_CAPACITY];
    ude_directory_entry entries[UDE_DIRECTORY_ENTRY_CAPACITY];
    int entry_count;
    int selected;
    int scroll;
    char status[96];
} trash_state;

static trash_state trash_ctx;

static void trash_refresh(void)
{
    char err[UDE_ERROR_CAPACITY] = {0};
    int count = ude_platform_list_directory(trash_ctx.trash_dir, trash_ctx.entries,
                                            UDE_DIRECTORY_ENTRY_CAPACITY, err, sizeof(err));
    trash_ctx.entry_count = count > 0 ? count : 0;
    if (trash_ctx.selected >= trash_ctx.entry_count) {
        trash_ctx.selected = trash_ctx.entry_count > 0 ? trash_ctx.entry_count - 1 : 0;
    }
    if (trash_ctx.scroll > trash_ctx.selected) {
        trash_ctx.scroll = trash_ctx.selected;
    }
}

static ude_rect
trash_btn_rect(ude_rect area, int idx)
{
    static const int widths[4] = {66, 62, 86, 66};
    int x = area.x + 8;
    for (int i = 0; i < idx; i++) {
        x += widths[i] + 6;
    }
    return ude_rect_make(x, area.y + 8, widths[idx], 22);
}

static void trash_draw(ude_window *window, ude_framebuffer *fb, ude_rect area, void *ctx)
{
    static const char *const labels[4] = {"Restore", "Delete", "Empty Trash", "Refresh"};
    ude_rect list = ude_rect_make(area.x + 8, area.y + 36, area.width - 16, area.height - 62);
    ude_rect status_bar = ude_rect_make(area.x + 8, area.y + area.height - 20, area.width - 16, 16);
    int rows = list.height / 18;

    (void)window;
    (void)ctx;
    ude_fb_fill_rect(fb, area, (ude_color){24, 32, 46});

    for (int i = 0; i < 4; i++) {
        ude_rect b = trash_btn_rect(area, i);
        ude_fb_fill_rect(fb, b, (ude_color){45, 58, 78});
        ude_fb_draw_outline(fb, b, 1, (ude_color){72, 92, 120});
        ude_fb_draw_text(fb, b.x + 6, b.y + 7, labels[i], (ude_color){232, 238, 246}, 1, b);
    }

    ude_fb_fill_rect(fb, list, (ude_color){15, 23, 36});
    ude_fb_draw_outline(fb, list, 1, (ude_color){52, 68, 92});

    if (trash_ctx.entry_count == 0) {
        ude_fb_draw_text(fb, list.x + 12, list.y + 12, "Trash is empty.",
                         (ude_color){148, 163, 184}, 1, list);
    } else {
        for (int r = 0; r < rows; r++) {
            int idx = trash_ctx.scroll + r;
            ude_rect row_rect;
            if (idx >= trash_ctx.entry_count) {
                break;
            }
            row_rect = ude_rect_make(list.x + 2, list.y + 2 + r * 18, list.width - 4, 18);
            if (idx == trash_ctx.selected) {
                ude_fb_fill_rect(fb, row_rect, (ude_color){42, 82, 136});
            }
            ude_fb_draw_text(fb, row_rect.x + 6, row_rect.y + 5, trash_ctx.entries[idx].name,
                             (ude_color){226, 232, 240}, 1, row_rect);
        }
    }

    ude_fb_draw_text(fb, status_bar.x, status_bar.y + 3, trash_ctx.status,
                     (ude_color){148, 163, 184}, 1, status_bar);
}

static bool trash_event(ude_window *window, const ude_event *ev, void *ctx)
{
    ude_rect area = ude_wm_window_content_area(window);
    ude_rect list = ude_rect_make(area.x + 8, area.y + 36, area.width - 16, area.height - 62);
    char err[UDE_ERROR_CAPACITY] = {0};

    (void)ctx;
    if (ev->type == UDE_EVENT_MOUSE_WHEEL) {
        trash_ctx.scroll += ev->data.mouse.wheel * 3;
        if (trash_ctx.scroll < 0) {
            trash_ctx.scroll = 0;
        }
        if (trash_ctx.scroll >= trash_ctx.entry_count) {
            trash_ctx.scroll = trash_ctx.entry_count > 0 ? trash_ctx.entry_count - 1 : 0;
        }
        return true;
    }

    if (ev->type != UDE_EVENT_MOUSE_DOWN || ev->data.mouse.button != UDE_MOUSE_BUTTON_LEFT) {
        return false;
    }

    for (int i = 0; i < 4; i++) {
        if (ude_rect_contains(trash_btn_rect(area, i), ev->data.mouse.x, ev->data.mouse.y)) {
            if (i == 0 && trash_ctx.selected >= 0 && trash_ctx.selected < trash_ctx.entry_count) {
                char src[UDE_PATH_CAPACITY];
                char dst[UDE_PATH_CAPACITY];
                const char *name = trash_ctx.entries[trash_ctx.selected].name;
                if (ude_platform_join_path(src, sizeof(src), trash_ctx.trash_dir, name) &&
                    ude_platform_join_path(dst, sizeof(dst), trash_ctx.restore_dir, name) &&
                    ude_platform_rename_path(src, dst, err, sizeof(err))) {
                    snprintf(trash_ctx.status, sizeof(trash_ctx.status), "Restored %s", name);
                    trash_refresh();
                } else {
                    snprintf(trash_ctx.status, sizeof(trash_ctx.status), "Restore failed");
                }
            } else if (i == 1 && trash_ctx.selected >= 0 &&
                       trash_ctx.selected < trash_ctx.entry_count) {
                char src[UDE_PATH_CAPACITY];
                const char *name = trash_ctx.entries[trash_ctx.selected].name;
                if (ude_platform_join_path(src, sizeof(src), trash_ctx.trash_dir, name) &&
                    ude_platform_remove_file(src, err, sizeof(err))) {
                    snprintf(trash_ctx.status, sizeof(trash_ctx.status), "Deleted %s", name);
                    trash_refresh();
                }
            } else if (i == 2) {
                for (int k = 0; k < trash_ctx.entry_count; k++) {
                    char src[UDE_PATH_CAPACITY];
                    if (ude_platform_join_path(src, sizeof(src), trash_ctx.trash_dir,
                                               trash_ctx.entries[k].name)) {
                        (void)ude_platform_remove_file(src, err, sizeof(err));
                    }
                }
                snprintf(trash_ctx.status, sizeof(trash_ctx.status), "Trash emptied");
                trash_refresh();
            } else if (i == 3) {
                trash_refresh();
                snprintf(trash_ctx.status, sizeof(trash_ctx.status), "Refreshed");
            }
            return true;
        }
    }

    if (ude_rect_contains(list, ev->data.mouse.x, ev->data.mouse.y)) {
        int idx = trash_ctx.scroll + (ev->data.mouse.y - list.y - 2) / 18;
        if (idx >= 0 && idx < trash_ctx.entry_count) {
            trash_ctx.selected = idx;
        }
        return true;
    }
    return true;
}

bool ude_app_open_trash(ude_window_manager *manager, const char *trash_dir, const char *restore_dir)
{
    char err[UDE_ERROR_CAPACITY] = {0};
    ude_window *existing = ude_wm_window_by_title(manager, "Unix - Trash");

    snprintf(trash_ctx.trash_dir, sizeof(trash_ctx.trash_dir), "%s",
             (trash_dir != NULL && trash_dir[0] != '\0') ? trash_dir : "/tmp/trash_root");
    snprintf(trash_ctx.restore_dir, sizeof(trash_ctx.restore_dir), "%s",
             (restore_dir != NULL && restore_dir[0] != '\0') ? restore_dir : "/");
    (void)ude_platform_create_directory(trash_ctx.trash_dir, err, sizeof(err));
    trash_refresh();
    snprintf(trash_ctx.status, sizeof(trash_ctx.status), "%d item(s) in Trash",
             trash_ctx.entry_count);

    if (existing != NULL) {
        ude_wm_restore_window(manager, existing);
        ude_wm_focus_window(manager, existing);
        return true;
    }
    existing = ude_wm_create_window(manager, "Unix - Trash", ude_rect_make(240, 120, 420, 280),
                                    UDE_WINDOW_KIND_FILE_MANAGER);
    if (existing == NULL) {
        return false;
    }
    existing->draw = trash_draw;
    existing->handle_event = trash_event;
    existing->application_context = &trash_ctx;
    return true;
}

/* -------------------------------------------------------------------------
 * 8. Unix - Paint (Interactive Pixel Canvas + PPM Export)
 * ------------------------------------------------------------------------- */
#define PAINT_W 240
#define PAINT_H 140

static const ude_color paint_palette[8] = {
    {248, 250, 252},
    {15, 23, 42},
    {239, 68, 68},
    {34, 197, 94},
    {56, 189, 248},
    {245, 158, 11},
    {168, 85, 247},
    {236, 72, 153},
};

typedef struct paint_state {
    uint8_t pixels[PAINT_W * PAINT_H * 3];
    int color_index;
    char save_dir[UDE_PATH_CAPACITY];
    char status[64];
    int dialog_mode; /* 0 = none, 1 = open, 2 = save */
    char dialog_path[UDE_PATH_CAPACITY];
} paint_state;

static paint_state paint_ctx;

static void paint_clear_canvas(void)
{
    memset(paint_ctx.pixels, 255, sizeof(paint_ctx.pixels));
}

static bool paint_save_ppm(const char *path)
{
    char err[UDE_ERROR_CAPACITY] = {0};
    char header[32];
    int hlen = snprintf(header, sizeof(header), "P6\n%d %d\n255\n", PAINT_W, PAINT_H);
    char *ppm_buf = (char *)malloc(32U + sizeof(paint_ctx.pixels));
    bool ok = false;

    if (ppm_buf != NULL && hlen > 0) {
        memcpy(ppm_buf, header, (size_t)hlen);
        memcpy(ppm_buf + hlen, paint_ctx.pixels, sizeof(paint_ctx.pixels));
        ok = ude_platform_write_file(path, ppm_buf, (size_t)hlen + sizeof(paint_ctx.pixels),
                                     err, sizeof(err));
        snprintf(paint_ctx.status, sizeof(paint_ctx.status), ok ? "Saved %s" : "Save failed", path);
    } else {
        snprintf(paint_ctx.status, sizeof(paint_ctx.status), "Out of memory");
    }
    free(ppm_buf);
    return ok;
}

static bool paint_load_ppm(const char *path)
{
    char err[UDE_ERROR_CAPACITY] = {0};
    size_t max_len = 64U + sizeof(paint_ctx.pixels);
    char *buf = (char *)malloc(max_len);
    size_t len = 0;
    size_t pos = 0;
    int w = 0;
    int h = 0;
    int maxv = 0;

    if (buf == NULL) {
        snprintf(paint_ctx.status, sizeof(paint_ctx.status), "Out of memory");
        return false;
    }
    if (!ude_platform_read_file(path, buf, max_len, &len, err, sizeof(err)) || len < 11) {
        free(buf);
        snprintf(paint_ctx.status, sizeof(paint_ctx.status), "Open failed");
        return false;
    }
    if (buf[0] != 'P' || buf[1] != '6') {
        free(buf);
        snprintf(paint_ctx.status, sizeof(paint_ctx.status), "Not a P6 PPM");
        return false;
    }
    pos = 2;
    for (int token = 0; token < 3; token++) {
        int val = 0;
        while (pos < len && (buf[pos] == ' ' || buf[pos] == '\n' || buf[pos] == '\r' ||
                             buf[pos] == '\t' || buf[pos] == '#')) {
            if (buf[pos] == '#') {
                while (pos < len && buf[pos] != '\n') {
                    pos++;
                }
            } else {
                pos++;
            }
        }
        while (pos < len && buf[pos] >= '0' && buf[pos] <= '9') {
            val = val * 10 + (buf[pos] - '0');
            pos++;
        }
        if (token == 0) {
            w = val;
        } else if (token == 1) {
            h = val;
        } else {
            maxv = val;
        }
    }
    if (pos < len) {
        pos++;
    }
    if (w <= 0 || h <= 0 || maxv <= 0 || pos >= len) {
        free(buf);
        snprintf(paint_ctx.status, sizeof(paint_ctx.status), "Invalid PPM header");
        return false;
    }
    paint_clear_canvas();
    for (int py = 0; py < PAINT_H; py++) {
        int sy = py * h / PAINT_H;
        for (int px = 0; px < PAINT_W; px++) {
            int sx = px * w / PAINT_W;
            size_t soff = pos + ((size_t)sy * (size_t)w + (size_t)sx) * 3U;
            size_t doff = ((size_t)py * PAINT_W + (size_t)px) * 3U;
            if (soff + 2U < len) {
                paint_ctx.pixels[doff] = (uint8_t)buf[soff];
                paint_ctx.pixels[doff + 1U] = (uint8_t)buf[soff + 1U];
                paint_ctx.pixels[doff + 2U] = (uint8_t)buf[soff + 2U];
            }
        }
    }
    free(buf);
    snprintf(paint_ctx.status, sizeof(paint_ctx.status), "Opened %s", path);
    return true;
}

static ude_rect paint_canvas_rect(ude_rect area)
{
    int cw = area.width - 16;
    int ch = area.height - 62;
    if (cw < PAINT_W) {
        cw = PAINT_W;
    }
    if (ch < PAINT_H) {
        ch = PAINT_H;
    }
    return ude_rect_make(area.x + 8, area.y + 36, cw, ch);
}

static void paint_draw(ude_window *window, ude_framebuffer *fb, ude_rect area, void *ctx)
{
    ude_rect canvas = paint_canvas_rect(area);
    ude_rect clear_btn = ude_rect_make(area.x + 216, area.y + 6, 48, 22);
    ude_rect open_btn = ude_rect_make(area.x + 270, area.y + 6, 48, 22);
    ude_rect save_btn = ude_rect_make(area.x + 324, area.y + 6, 48, 22);

    (void)window;
    (void)ctx;
    ude_fb_fill_rect(fb, area, (ude_color){35, 38, 41});

    for (int i = 0; i < 8; i++) {
        ude_rect sw = ude_rect_make(area.x + 8 + i * 25, area.y + 6, 20, 20);
        ude_fb_fill_rect(fb, sw, paint_palette[i]);
        ude_fb_draw_outline(fb, sw, i == paint_ctx.color_index ? 2 : 1,
                            i == paint_ctx.color_index ? (ude_color){61, 174, 233}
                                                       : (ude_color){72, 92, 120});
    }

    ude_fb_fill_rect(fb, clear_btn, (ude_color){49, 54, 59});
    ude_fb_draw_text(fb, clear_btn.x + 7, clear_btn.y + 7, "Clear",
                     (ude_color){239, 240, 241}, 1, clear_btn);
    ude_fb_fill_rect(fb, open_btn, (ude_color){49, 54, 59});
    ude_fb_draw_text(fb, open_btn.x + 9, open_btn.y + 7, "Open",
                     (ude_color){239, 240, 241}, 1, open_btn);
    ude_fb_fill_rect(fb, save_btn, (ude_color){61, 174, 233});
    ude_fb_draw_text(fb, save_btn.x + 9, save_btn.y + 7, "Save", (ude_color){15, 19, 22}, 1,
                     save_btn);

    ude_fb_draw_outline(fb, ude_rect_make(canvas.x - 1, canvas.y - 1, canvas.width + 2,
                                          canvas.height + 2),
                        1, (ude_color){72, 92, 120});
    for (int cy = 0; cy < canvas.height; cy++) {
        int py = cy * PAINT_H / canvas.height;
        for (int cx = 0; cx < canvas.width; cx++) {
            int px = cx * PAINT_W / canvas.width;
            size_t off = ((size_t)py * PAINT_W + (size_t)px) * 3U;
            ude_fb_put_pixel(fb, canvas.x + cx, canvas.y + cy,
                             (ude_color){paint_ctx.pixels[off], paint_ctx.pixels[off + 1U],
                                         paint_ctx.pixels[off + 2U]});
        }
    }

    ude_fb_draw_text(fb, area.x + 8, canvas.y + canvas.height + 6, paint_ctx.status,
                     (ude_color){161, 169, 177}, 1, area);

    if (paint_ctx.dialog_mode != 0) {
        ude_rect dlg = ude_rect_make(area.x + 20, area.y + 44,
                                     area.width > 340 ? area.width - 40 : 300, 148);
        ude_rect field = ude_rect_make(dlg.x + 12, dlg.y + 34, dlg.width - 24, 24);
        ude_rect ok_btn = ude_rect_make(dlg.x + 12, dlg.y + 108, 96, 24);
        ude_rect cancel_btn = ude_rect_make(dlg.x + 118, dlg.y + 108, 96, 24);
        ude_fb_fill_rect(fb, dlg, (ude_color){27, 30, 32});
        ude_fb_draw_outline(fb, dlg, 1, (ude_color){61, 174, 233});
        ude_fb_draw_text(fb, dlg.x + 12, dlg.y + 10,
                         paint_ctx.dialog_mode == 1 ? "Open PPM File Path:" : "Save PPM File Path:",
                         (ude_color){239, 240, 241}, 1, dlg);
        ude_fb_fill_rect(fb, field, (ude_color){18, 22, 26});
        ude_fb_draw_outline(fb, field, 1, (ude_color){61, 174, 233});
        ude_fb_draw_text(fb, field.x + 6, field.y + 7, paint_ctx.dialog_path,
                         (ude_color){239, 240, 241}, 1, field);
        ude_fb_draw_text(fb, dlg.x + 12, dlg.y + 68, "Type path, press Enter or click OK",
                         (ude_color){161, 169, 177}, 1, dlg);
        ude_fb_fill_rect(fb, ok_btn, (ude_color){61, 174, 233});
        ude_fb_draw_text(fb, ok_btn.x + 36, ok_btn.y + 7, "OK",
                         (ude_color){15, 19, 22}, 1, ok_btn);
        ude_fb_fill_rect(fb, cancel_btn, (ude_color){49, 54, 59});
        ude_fb_draw_text(fb, cancel_btn.x + 24, cancel_btn.y + 7, "Cancel",
                         (ude_color){239, 240, 241}, 1, cancel_btn);
    }
}

static void paint_dab(int cx, int cy)
{
    ude_color c = paint_palette[paint_ctx.color_index];
    for (int dy = -2; dy <= 2; dy++) {
        for (int dx = -2; dx <= 2; dx++) {
            int px = cx + dx;
            int py = cy + dy;
            if (px >= 0 && py >= 0 && px < PAINT_W && py < PAINT_H) {
                size_t off = ((size_t)py * PAINT_W + (size_t)px) * 3U;
                paint_ctx.pixels[off] = c.red;
                paint_ctx.pixels[off + 1U] = c.green;
                paint_ctx.pixels[off + 2U] = c.blue;
            }
        }
    }
}

static bool paint_event(ude_window *window, const ude_event *ev, void *ctx)
{
    ude_rect area = ude_wm_window_content_area(window);
    ude_rect canvas = paint_canvas_rect(area);
    ude_rect clear_btn = ude_rect_make(area.x + 216, area.y + 6, 48, 22);
    ude_rect open_btn = ude_rect_make(area.x + 270, area.y + 6, 48, 22);
    ude_rect save_btn = ude_rect_make(area.x + 324, area.y + 6, 48, 22);

    (void)ctx;
    if (paint_ctx.dialog_mode != 0) {
        if (ev->type == UDE_EVENT_KEY_DOWN) {
            int kc = ev->data.key.keycode;
            char ch = ev->data.key.character;
            if (kc == UDE_KEY_ESCAPE) {
                paint_ctx.dialog_mode = 0;
                return true;
            }
            if (kc == UDE_KEY_ENTER) {
                if (paint_ctx.dialog_mode == 1) {
                    paint_load_ppm(paint_ctx.dialog_path);
                } else {
                    paint_save_ppm(paint_ctx.dialog_path);
                }
                paint_ctx.dialog_mode = 0;
                return true;
            }
            if (kc == UDE_KEY_BACKSPACE) {
                size_t l = strlen(paint_ctx.dialog_path);
                if (l > 0) {
                    paint_ctx.dialog_path[l - 1] = '\0';
                }
                return true;
            }
            if (ch >= 32 && ch < 127) {
                size_t l = strlen(paint_ctx.dialog_path);
                if (l + 1 < sizeof(paint_ctx.dialog_path)) {
                    paint_ctx.dialog_path[l] = ch;
                    paint_ctx.dialog_path[l + 1] = '\0';
                }
                return true;
            }
            return true;
        }
        if (ev->type == UDE_EVENT_MOUSE_DOWN && ev->data.mouse.button == UDE_MOUSE_BUTTON_LEFT) {
            ude_rect dlg = ude_rect_make(area.x + 20, area.y + 44,
                                         area.width > 340 ? area.width - 40 : 300, 148);
            ude_rect ok_btn = ude_rect_make(dlg.x + 12, dlg.y + 108, 96, 24);
            ude_rect cancel_btn = ude_rect_make(dlg.x + 118, dlg.y + 108, 96, 24);
            if (ude_rect_contains(ok_btn, ev->data.mouse.x, ev->data.mouse.y)) {
                if (paint_ctx.dialog_mode == 1) {
                    paint_load_ppm(paint_ctx.dialog_path);
                } else {
                    paint_save_ppm(paint_ctx.dialog_path);
                }
                paint_ctx.dialog_mode = 0;
            } else if (ude_rect_contains(cancel_btn, ev->data.mouse.x, ev->data.mouse.y)) {
                paint_ctx.dialog_mode = 0;
            }
            return true;
        }
        return false;
    }

    if (ev->type == UDE_EVENT_MOUSE_MOVE && (ev->data.mouse.button & UDE_MOUSE_BUTTON_LEFT) != 0) {
        if (ude_rect_contains(canvas, ev->data.mouse.x, ev->data.mouse.y)) {
            int px = (ev->data.mouse.x - canvas.x) * PAINT_W / canvas.width;
            int py = (ev->data.mouse.y - canvas.y) * PAINT_H / canvas.height;
            paint_dab(px, py);
            return true;
        }
        return false;
    }

    if (ev->type != UDE_EVENT_MOUSE_DOWN || ev->data.mouse.button != UDE_MOUSE_BUTTON_LEFT) {
        return false;
    }

    for (int i = 0; i < 8; i++) {
        ude_rect sw = ude_rect_make(area.x + 8 + i * 25, area.y + 6, 20, 20);
        if (ude_rect_contains(sw, ev->data.mouse.x, ev->data.mouse.y)) {
            paint_ctx.color_index = i;
            return true;
        }
    }

    if (ude_rect_contains(clear_btn, ev->data.mouse.x, ev->data.mouse.y)) {
        paint_clear_canvas();
        snprintf(paint_ctx.status, sizeof(paint_ctx.status), "Canvas cleared");
        return true;
    }

    if (ude_rect_contains(open_btn, ev->data.mouse.x, ev->data.mouse.y)) {
        paint_ctx.dialog_mode = 1;
        if (paint_ctx.dialog_path[0] == '\0') {
            ude_platform_join_path(paint_ctx.dialog_path, sizeof(paint_ctx.dialog_path),
                                   paint_ctx.save_dir, "drawing.ppm");
        }
        return true;
    }

    if (ude_rect_contains(save_btn, ev->data.mouse.x, ev->data.mouse.y)) {
        paint_ctx.dialog_mode = 2;
        if (paint_ctx.dialog_path[0] == '\0') {
            ude_platform_join_path(paint_ctx.dialog_path, sizeof(paint_ctx.dialog_path),
                                   paint_ctx.save_dir, "drawing.ppm");
        }
        return true;
    }

    if (ude_rect_contains(canvas, ev->data.mouse.x, ev->data.mouse.y)) {
        int px = (ev->data.mouse.x - canvas.x) * PAINT_W / canvas.width;
        int py = (ev->data.mouse.y - canvas.y) * PAINT_H / canvas.height;
        paint_dab(px, py);
        return true;
    }
    return true;
}

bool ude_app_open_paint(ude_window_manager *manager, const char *save_dir)
{
    ude_window *existing = ude_wm_window_by_title(manager, "Unix - Paint");
    snprintf(paint_ctx.save_dir, sizeof(paint_ctx.save_dir), "%s",
             (save_dir != NULL && save_dir[0] != '\0') ? save_dir : "/tmp");
    if (paint_ctx.status[0] == '\0') {
        paint_clear_canvas();
        paint_ctx.color_index = 4;
        snprintf(paint_ctx.status, sizeof(paint_ctx.status), "Drag to draw; Open/Save PPM");
    }
    if (existing != NULL) {
        ude_wm_restore_window(manager, existing);
        ude_wm_focus_window(manager, existing);
        return true;
    }
    existing = ude_wm_create_window(manager, "Unix - Paint", ude_rect_make(220, 90, 390, 270),
                                    UDE_WINDOW_KIND_EDITOR);
    if (existing == NULL) {
        return false;
    }
    existing->draw = paint_draw;
    existing->handle_event = paint_event;
    existing->application_context = &paint_ctx;
    return true;
}

void ude_apps_reset(void)
{
    memset(&app_mgr_state, 0, sizeof(app_mgr_state));
    memset(&calculator_state, 0, sizeof(calculator_state));
    memset(&sysmon_ctx, 0, sizeof(sysmon_ctx));
    memset(&cmd_browser, 0, sizeof(cmd_browser));
    memset(&viewer_state, 0, sizeof(viewer_state));
    memset(&trash_ctx, 0, sizeof(trash_ctx));
    memset(&paint_ctx, 0, sizeof(paint_ctx));
}
