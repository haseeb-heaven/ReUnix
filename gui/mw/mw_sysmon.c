/* ReUnix project code; not part of original Research Unix V7.
 *
 * KDE System Monitor-inspired window: live kernel memory stats from
 * /dev/fb0, RTC time, session PID/UID, and running UDE application list
 * with interactive Focus and Close actions.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <v7_sys.h>

#include "mw/mw_ui.h"
#include "mw/mw_v7host.h"

#define SYSMON_WIDTH 500
#define SYSMON_HEIGHT 360
#define SYSMON_LIST_Y 154
#define SYSMON_ROW_H 24

static mw_app sysmon_app;
static int32_t sysmon_last_sec = -1;

static void sysmon_draw(mw_app *app)
{
    GR_WINDOW_ID wid = app->wid;
    struct reunix_mem_info minfo;
    unsigned int total_kb = 0;
    unsigned int used_kb = 0;
    unsigned int free_kb = 0;
    int pct = 0;
    int bar_w;
    char line[72];
    int row = 0;
    int i;

    mw_fill_rect(wid, mw_gc, 0, 0, SYSMON_WIDTH, SYSMON_HEIGHT, MW_COLOR_PANEL);

    /* Memory Card. */
    mw_fill_rect(wid, mw_gc, 14, 14, SYSMON_WIDTH - 28, 108, MW_COLOR_CARD);
    mw_frame_rect(wid, mw_gc, 14, 14, SYSMON_WIDTH - 28, 108, MW_COLOR_CARD_BORDER);
    mw_draw_text(wid, mw_gc, 24, 22, "Kernel Memory & Session", MW_COLOR_ACCENT);

    if (mw_v7host_get_mem_info(&minfo) && minfo.usable_pages > 0U) {
        total_kb = minfo.usable_pages * (minfo.page_size / 1024U);
        used_kb = minfo.used_pages * (minfo.page_size / 1024U);
        free_kb = minfo.free_pages * (minfo.page_size / 1024U);
        pct = (int)((used_kb * 100U) / total_kb);
    }
    (void)snprintf(line, sizeof(line), "Usable: %u KiB   Used: %u KiB (%d%%)   Free: %u KiB",
                   total_kb, used_kb, pct, free_kb);
    mw_draw_text_limited(wid, mw_gc, 24, 46, line, 56, MW_COLOR_PANEL_TEXT);

    mw_fill_rect(wid, mw_gc, 24, 70, SYSMON_WIDTH - 48, 14, MW_COLOR_PANEL);
    bar_w = ((SYSMON_WIDTH - 48) * pct) / 100;
    if (bar_w > 0)
        mw_fill_rect(wid, mw_gc, 24, 70, bar_w, 14, MW_COLOR_SUCCESS);
    mw_frame_rect(wid, mw_gc, 24, 70, SYSMON_WIDTH - 48, 14, MW_COLOR_CARD_BORDER);

    (void)snprintf(line, sizeof(line), "Session PID: %d   UID: %d   Architecture: IA-32 V7",
                   v7_getpid(), v7_getuid());
    mw_draw_text_limited(wid, mw_gc, 24, 96, line, 56, MW_COLOR_MUTED);

    /* Open Desktop Windows List. */
    mw_draw_text(wid, mw_gc, 16, 132, "Open UDE Applications", MW_COLOR_PANEL_TEXT);
    for (i = 0; i < mw_app_count() && row < 7; i++) {
        mw_app *item = mw_app_at(i);
        int y;

        if (item == NULL || !item->open)
            continue;
        y = SYSMON_LIST_Y + row * SYSMON_ROW_H;
        mw_fill_rect(wid, mw_gc, 14, y, SYSMON_WIDTH - 28, SYSMON_ROW_H - 2, MW_COLOR_CARD);
        mw_draw_icon_glyph(wid, mw_gc, 20, y + 3, 16, item->id);
        mw_draw_text(wid, mw_gc, 44, y + 4, item->title, MW_COLOR_PANEL_TEXT);
        mw_draw_button(wid, mw_gc, SYSMON_WIDTH - 148, y + 2, 58, 18, "Focus", false, false);
        mw_draw_button(wid, mw_gc, SYSMON_WIDTH - 84, y + 2, 58, 18, "Close", false, true);
        row++;
    }
    GrFlush();
}

static void sysmon_event(mw_app *app, GR_EVENT *event)
{
    if (event->type == GR_EVENT_TYPE_EXPOSURE && event->exposure.wid == app->wid) {
        sysmon_draw(app);
    } else if (event->type == GR_EVENT_TYPE_BUTTON_DOWN && event->button.wid == app->wid) {
        int x = event->button.x;
        int y = event->button.y;
        int target_row = (y - SYSMON_LIST_Y) / SYSMON_ROW_H;
        int row = 0;
        int i;

        GrSetFocus(app->wid);
        if (y >= SYSMON_LIST_Y && target_row >= 0) {
            for (i = 0; i < mw_app_count(); i++) {
                mw_app *item = mw_app_at(i);
                if (item == NULL || !item->open)
                    continue;
                if (row == target_row) {
                    if (x >= SYSMON_WIDTH - 148 && x < SYSMON_WIDTH - 90)
                        mw_app_focus(item);
                    else if (x >= SYSMON_WIDTH - 84 && x < SYSMON_WIDTH - 26)
                        mw_app_close(item);
                    break;
                }
                row++;
            }
            if (app->open)
                sysmon_draw(app);
        }
    }
}

static void sysmon_tick(mw_app *app)
{
    int32_t now = mw_local_time(NULL);

    if (now != sysmon_last_sec) {
        sysmon_last_sec = now;
        sysmon_draw(app);
    }
}

static void sysmon_open(mw_app *app)
{
    app->x = 420;
    app->y = 220;
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       SYSMON_WIDTH, SYSMON_HEIGHT, MW_COLOR_PANEL))
        return;
    sysmon_draw(app);
}

void mw_sysmon_register(void)
{
    memset(&sysmon_app, 0, sizeof(sysmon_app));
    sysmon_app.id = "sysmon";
    sysmon_app.title = "SysMon";
    sysmon_app.subtitle = "Memory and open apps";
    sysmon_app.open_window = sysmon_open;
    sysmon_app.event = sysmon_event;
    sysmon_app.tick = sysmon_tick;
    mw_app_register(&sysmon_app);
}
