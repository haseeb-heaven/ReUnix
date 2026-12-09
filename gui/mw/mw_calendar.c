/* ReUnix project code; not part of original Research Unix V7.
 *
 * UCalendar: UDE interactive month calendar using pure-C11
 * Gregorian math (mw_calutil.c) and V7 RTC time (mw_local_time).
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "mw/mw_calutil.h"
#include "mw/mw_theme.h"
#include "mw/mw_ui.h"

#define CAL_WIDTH 440
#define CAL_HEIGHT 360
#define CAL_HEADER_H 42
#define CAL_GRID_X 18
#define CAL_GRID_Y 76
#define CAL_CELL_W 58
#define CAL_CELL_H 38

typedef struct calendar_state {
    mw_app *app;
    int view_year;
    int view_month;
    int selected_day;
    int today_year;
    int today_month;
    int today_day;
} calendar_state;

static mw_app calendar_app;
static calendar_state calendar;

static void calendar_sync_today(calendar_state *state)
{
    time_t now = (time_t)mw_local_time(NULL);
    struct tm *parts = localtime(&now);

    if (parts != NULL) {
        state->today_year = parts->tm_year + 1900;
        state->today_month = parts->tm_mon + 1;
        state->today_day = parts->tm_mday;
    } else {
        state->today_year = 2026;
        state->today_month = 12;
        state->today_day = 9;
    }
    state->view_year = state->today_year;
    state->view_month = state->today_month;
    state->selected_day = state->today_day;
}

static void calendar_draw(calendar_state *state)
{
    static const char *const dow[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    const mw_theme_palette *th = mw_theme_current();
    GR_WINDOW_ID wid = state->app->wid;
    char title[40];
    char footer[64];
    int first_wd;
    int days;
    int day;
    int col;

    mw_fill_rect(wid, mw_gc, 0, 0, CAL_WIDTH, CAL_HEIGHT, th->panel);
    mw_fill_rect(wid, mw_gc, 0, 0, CAL_WIDTH, CAL_HEADER_H, th->card);
    mw_fill_rect(wid, mw_gc, 0, CAL_HEADER_H - 1, CAL_WIDTH, 1, th->accent);

    mw_draw_button(wid, mw_gc, 12, 8, 56, 26, "< Prev", false, false);
    mw_draw_button(wid, mw_gc, 74, 8, 56, 26, "Today", false, true);
    mw_draw_button(wid, mw_gc, CAL_WIDTH - 68, 8, 56, 26, "Next >", false, false);

    (void)snprintf(title, sizeof(title), "%s %d",
                   mw_cal_month_name(state->view_month), state->view_year);
    mw_draw_text(wid, mw_gc, 154, 13, title, th->panel_text);

    for (col = 0; col < 7; col++) {
        mw_draw_text(wid, mw_gc, CAL_GRID_X + col * CAL_CELL_W + 16, 52, dow[col],
                     col == 0 ? MW_COLOR_DANGER : th->accent);
    }

    first_wd = mw_cal_weekday(state->view_year, state->view_month, 1);
    days = mw_cal_days_in_month(state->view_year, state->view_month);
    for (day = 1; day <= days; day++) {
        int slot = first_wd + (day - 1);
        int row = slot / 7;
        int c = slot % 7;
        int x = CAL_GRID_X + c * CAL_CELL_W;
        int y = CAL_GRID_Y + row * CAL_CELL_H;
        bool is_today = (state->view_year == state->today_year &&
                         state->view_month == state->today_month &&
                         day == state->today_day);
        bool is_sel = (day == state->selected_day);
        char num[8];

        if (is_today)
            mw_fill_rect(wid, mw_gc, x + 2, y + 2, CAL_CELL_W - 4, CAL_CELL_H - 4,
                         th->select);
        else if (is_sel)
            mw_fill_rect(wid, mw_gc, x + 2, y + 2, CAL_CELL_W - 4, CAL_CELL_H - 4,
                         th->button_hi);
        else
            mw_fill_rect(wid, mw_gc, x + 2, y + 2, CAL_CELL_W - 4, CAL_CELL_H - 4,
                         th->card);

        mw_frame_rect(wid, mw_gc, x + 2, y + 2, CAL_CELL_W - 4, CAL_CELL_H - 4,
                      is_sel ? th->accent : th->card_border);
        (void)snprintf(num, sizeof(num), "%d", day);
        mw_draw_text(wid, mw_gc, x + 18, y + 12, num,
                     is_today ? th->select_text : th->panel_text);
    }

    mw_fill_rect(wid, mw_gc, 0, CAL_HEIGHT - 28, CAL_WIDTH, 28, th->card);
    (void)snprintf(footer, sizeof(footer), "Selected: %04d-%02d-%02d   Today: %04d-%02d-%02d",
                   state->view_year, state->view_month, state->selected_day,
                   state->today_year, state->today_month, state->today_day);
    mw_draw_text(wid, mw_gc, 14, CAL_HEIGHT - 22, footer, th->muted);
    GrFlush();
}

static void calendar_draw_cb(mw_app *app)
{
    calendar_draw((calendar_state *)app->data);
}

static void calendar_event(mw_app *app, GR_EVENT *event)
{
    calendar_state *state = (calendar_state *)app->data;

    if (event->type == GR_EVENT_TYPE_EXPOSURE && event->exposure.wid == app->wid) {
        calendar_draw(state);
    } else if (event->type == GR_EVENT_TYPE_BUTTON_DOWN && event->button.wid == app->wid) {
        int x = event->button.x;
        int y = event->button.y;

        GrSetFocus(app->wid);
        if (y < CAL_HEADER_H) {
            if (x >= 12 && x < 68) {
                mw_cal_prev_month(&state->view_year, &state->view_month);
                state->selected_day = 1;
            } else if (x >= 74 && x < 130) {
                calendar_sync_today(state);
            } else if (x >= CAL_WIDTH - 68 && x < CAL_WIDTH - 12) {
                mw_cal_next_month(&state->view_year, &state->view_month);
                state->selected_day = 1;
            }
            calendar_draw(state);
        } else if (x >= CAL_GRID_X && y >= CAL_GRID_Y) {
            int col = (x - CAL_GRID_X) / CAL_CELL_W;
            int row = (y - CAL_GRID_Y) / CAL_CELL_H;
            int slot = row * 7 + col;
            int first_wd = mw_cal_weekday(state->view_year, state->view_month, 1);
            int days = mw_cal_days_in_month(state->view_year, state->view_month);
            int day = slot - first_wd + 1;

            if (col >= 0 && col < 7 && day >= 1 && day <= days) {
                state->selected_day = day;
                calendar_draw(state);
            }
        }
    }
}

static void calendar_open(mw_app *app)
{
    calendar_state *state = (calendar_state *)app->data;

    app->x = 420;
    app->y = 180;
    calendar_sync_today(state);
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       CAL_WIDTH, CAL_HEIGHT, MW_COLOR_PANEL))
        return;
    calendar_draw(state);
}

void mw_calendar_register(void)
{
    memset(&calendar_app, 0, sizeof(calendar_app));
    memset(&calendar, 0, sizeof(calendar));
    calendar.app = &calendar_app;
    calendar_app.id = "calendar";
    calendar_app.title = "UCalendar";
    calendar_app.subtitle = "Monthly date planner";
    calendar_app.open_window = calendar_open;
    calendar_app.draw = calendar_draw_cb;
    calendar_app.event = calendar_event;
    calendar_app.data = &calendar;
    mw_app_register(&calendar_app);
}
