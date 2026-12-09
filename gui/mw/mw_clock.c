/* ReUnix project code; not part of original Research Unix V7. */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <v7_sys.h>

#include "mw/mw_theme.h"
#include "mw/mw_ui.h"

#define CLOCK_WIDTH 320
#define CLOCK_HEIGHT 210

static mw_app clock_app;
static int clock_tab = 0; /* 0=Clock, 1=Stopwatch, 2=Timer */
static int clock_last_second = -1;
static bool sw_running;
static int32_t sw_elapsed;
static int32_t sw_last_sec;
static bool tm_running;
static int32_t tm_remain = 60;
static int32_t tm_last_sec;

static void clock_draw(mw_app *app)
{
    static const char *const weekdays[] = {"Sunday", "Monday", "Tuesday", "Wednesday",
                                           "Thursday", "Friday", "Saturday"};
    static const char *const months[] = {"January", "February", "March", "April", "May",
                                         "June", "July", "August", "September", "October",
                                         "November", "December"};
    const mw_theme_palette *th = mw_theme_current();
    time_t now = (time_t)mw_local_time(NULL);
    struct tm *parts = localtime(&now);
    char buf[32];
    char date[40];

    mw_fill_rect(app->wid, mw_gc, 0, 0, CLOCK_WIDTH, CLOCK_HEIGHT, th->panel);
    mw_fill_rect(app->wid, mw_gc, 0, 0, CLOCK_WIDTH, 34, th->card);
    mw_fill_rect(app->wid, mw_gc, 0, 32, CLOCK_WIDTH, 2, th->accent);
    mw_draw_button(app->wid, mw_gc, 8, 5, 86, 24, "Clock", clock_tab == 0, clock_tab == 0);
    mw_draw_button(app->wid, mw_gc, 102, 5, 104, 24, "Stopwatch", clock_tab == 1, clock_tab == 1);
    mw_draw_button(app->wid, mw_gc, 214, 5, 96, 24, "Timer", clock_tab == 2, clock_tab == 2);

    if (clock_tab == 0 && parts != NULL) {
        (void)snprintf(buf, sizeof(buf), "%02d:%02d:%02d", parts->tm_hour, parts->tm_min,
                       parts->tm_sec);
        (void)snprintf(date, sizeof(date), "%s %d %s %d", weekdays[parts->tm_wday],
                       parts->tm_mday, months[parts->tm_mon], parts->tm_year + 1900);
        mw_draw_text(app->wid, mw_gc, 18, 60, buf, th->panel_text);
        mw_draw_text(app->wid, mw_gc, 18, 98, date, th->accent);
        mw_draw_text(app->wid, mw_gc, 18, 146, "Local time (/etc/reunix_tz)", th->muted);
        clock_last_second = parts->tm_sec;
    } else if (clock_tab == 1) {
        (void)snprintf(buf, sizeof(buf), "%02d:%02d", (int)(sw_elapsed / 60),
                       (int)(sw_elapsed % 60));
        mw_draw_text(app->wid, mw_gc, 18, 66, "Elapsed:", th->muted);
        mw_draw_text(app->wid, mw_gc, 100, 66, buf, th->panel_text);
        mw_draw_button(app->wid, mw_gc, 18, 120, 126, 30,
                       sw_running ? "Pause" : "Start", sw_running, true);
        mw_draw_button(app->wid, mw_gc, 156, 120, 126, 30, "Reset", false, false);
    } else {
        (void)snprintf(buf, sizeof(buf), "%02d:%02d", (int)(tm_remain / 60),
                       (int)(tm_remain % 60));
        mw_draw_text(app->wid, mw_gc, 18, 58, "Countdown:", th->muted);
        mw_draw_text(app->wid, mw_gc, 114, 58, buf,
                     tm_remain == 0 ? th->accent : th->panel_text);
        mw_draw_button(app->wid, mw_gc, 18, 98, 66, 26, "+1m", false, false);
        mw_draw_button(app->wid, mw_gc, 92, 98, 66, 26, "+10s", false, false);
        mw_draw_button(app->wid, mw_gc, 18, 134, 126, 30,
                       tm_running ? "Pause" : "Start", tm_running, true);
        mw_draw_button(app->wid, mw_gc, 156, 134, 126, 30, "Reset", false, false);
    }
    GrFlush();
}

static void clock_event(mw_app *app, GR_EVENT *event)
{
    if (event->type == GR_EVENT_TYPE_EXPOSURE && event->exposure.wid == app->wid) {
        clock_draw(app);
    } else if (event->type == GR_EVENT_TYPE_BUTTON_DOWN && event->button.wid == app->wid) {
        int x = event->button.x;
        int y = event->button.y;

        GrSetFocus(app->wid);
        if (y >= 5 && y < 29) {
            if (x >= 8 && x < 94) clock_tab = 0;
            else if (x >= 102 && x < 206) clock_tab = 1;
            else if (x >= 214 && x < 310) clock_tab = 2;
            clock_draw(app);
            return;
        }
        if (clock_tab == 1 && y >= 120 && y < 150) {
            if (x >= 18 && x < 144) {
                sw_running = !sw_running;
                sw_last_sec = v7_time(NULL);
            } else if (x >= 156 && x < 282) {
                sw_running = false;
                sw_elapsed = 0;
            }
            clock_draw(app);
        } else if (clock_tab == 2) {
            if (y >= 98 && y < 124) {
                if (x >= 18 && x < 84) tm_remain += 60;
                else if (x >= 92 && x < 158) tm_remain += 10;
                clock_draw(app);
            } else if (y >= 134 && y < 164) {
                if (x >= 18 && x < 144) {
                    tm_running = !tm_running;
                    tm_last_sec = v7_time(NULL);
                } else if (x >= 156 && x < 282) {
                    tm_running = false;
                    tm_remain = 60;
                }
                clock_draw(app);
            }
        }
    }
}

static void clock_open(mw_app *app)
{
    app->x = 640;
    app->y = 90;
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       CLOCK_WIDTH, CLOCK_HEIGHT, MW_COLOR_PANEL))
        return;
    clock_draw(app);
}

static void clock_tick(mw_app *app)
{
    int32_t raw_now = v7_time(NULL);
    time_t now = (time_t)mw_local_time(NULL);
    struct tm *parts = localtime(&now);
    bool dirty = false;

    if (sw_running && raw_now > sw_last_sec) {
        sw_elapsed += (raw_now - sw_last_sec);
        sw_last_sec = raw_now;
        if (clock_tab == 1) dirty = true;
    }
    if (tm_running && raw_now > tm_last_sec) {
        int32_t dt = raw_now - tm_last_sec;
        tm_last_sec = raw_now;
        tm_remain = (tm_remain > dt) ? (tm_remain - dt) : 0;
        if (tm_remain == 0) tm_running = false;
        if (clock_tab == 2) dirty = true;
    }
    if (clock_tab == 0 && parts != NULL && parts->tm_sec != clock_last_second)
        dirty = true;
    if (dirty)
        clock_draw(app);
}

void mw_clock_register(void)
{
    memset(&clock_app, 0, sizeof(clock_app));
    clock_app.id = "clock";
    clock_app.title = "UClock";
    clock_app.subtitle = "Clock, stopwatch & timer";
    clock_app.open_window = clock_open;
    clock_app.draw = clock_draw;
    clock_app.event = clock_event;
    clock_app.tick = clock_tick;
    mw_app_register(&clock_app);
}
