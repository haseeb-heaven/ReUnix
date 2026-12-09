/* ReUnix project code; not part of original Research Unix V7. */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "mw/mw_theme.h"
#include "mw/mw_ui.h"

#define CLOCK_WIDTH 260
#define CLOCK_HEIGHT 160

static mw_app clock_app;
static int clock_last_second = -1;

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
    char clock[16];
    char date[40];

    if (parts == NULL)
        return;
    (void)snprintf(clock, sizeof(clock), "%02d:%02d:%02d", parts->tm_hour, parts->tm_min,
                   parts->tm_sec);
    (void)snprintf(date, sizeof(date), "%s %d %s %d", weekdays[parts->tm_wday],
                   parts->tm_mday, months[parts->tm_mon], parts->tm_year + 1900);

    mw_fill_rect(app->wid, mw_gc, 0, 0, CLOCK_WIDTH, CLOCK_HEIGHT, th->panel);
    mw_fill_rect(app->wid, mw_gc, 0, 0, CLOCK_WIDTH, 32, th->card);
    mw_fill_rect(app->wid, mw_gc, 0, 31, CLOCK_WIDTH, 1, th->accent);
    mw_draw_text(app->wid, mw_gc, 14, 8, "UClock", th->accent);
    mw_draw_text(app->wid, mw_gc, 14, 54, clock, th->panel_text);
    mw_draw_text(app->wid, mw_gc, 14, 88, date, th->panel_text);
    mw_draw_text(app->wid, mw_gc, 14, 122, "Local time (/etc/reunix_tz)", th->muted);
    GrFlush();
    clock_last_second = parts->tm_sec;
}

static void clock_event(mw_app *app, GR_EVENT *event)
{
    if (event->type == GR_EVENT_TYPE_EXPOSURE && event->exposure.wid == app->wid)
        clock_draw(app);
    else if (event->type == GR_EVENT_TYPE_BUTTON_DOWN && event->button.wid == app->wid)
        GrSetFocus(app->wid);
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
    time_t now = (time_t)mw_local_time(NULL);
    struct tm *parts = localtime(&now);

    if (parts != NULL && parts->tm_sec != clock_last_second)
        clock_draw(app);
}

void mw_clock_register(void)
{
    memset(&clock_app, 0, sizeof(clock_app));
    clock_app.id = "clock";
    clock_app.title = "UClock";
    clock_app.subtitle = "RTC wall clock";
    clock_app.open_window = clock_open;
    clock_app.draw = clock_draw;
    clock_app.event = clock_event;
    clock_app.tick = clock_tick;
    mw_app_register(&clock_app);
}
