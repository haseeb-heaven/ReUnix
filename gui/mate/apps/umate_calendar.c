/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "umate/umate_app.h"
#include "umate/umate_theme.h"

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <v7_sys.h>

static umate_app cal_app;
static int view_month = -1;
static int view_year = -1;

static int days_in_month(int m, int y)
{
    static const int d[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (m == 1 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0))
        return 29;
    return d[m];
}

static void cal_ensure_now(void)
{
    int32_t now = v7_time(NULL);
    int32_t z;
    int32_t era;
    uint32_t doe;
    uint32_t yoe;
    int32_t y;
    uint32_t doy;
    uint32_t mp;
    int m;

    if (view_year >= 0)
        return;
    z = (now >= 0 ? now / 86400 : 0) + 719468;
    era = (z >= 0 ? z : z - 146096) / 146097;
    doe = (uint32_t)(z - era * 146097);
    yoe = (doe - doe / 1460U + doe / 36524U - doe / 146096U) / 365U;
    y = (int32_t)yoe + era * 400;
    doy = doe - (365U * yoe + yoe / 4U - yoe / 100U);
    mp = (5U * doy + 2U) / 153U;
    m = (int)mp + (mp < 10U ? 3 : -9);
    view_year = y + (m <= 2 ? 1 : 0);
    view_month = m - 1;
}

static int calc_wday(int y, int m, int d)
{
    static const int t[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    if (m < 3)
        y -= 1;
    return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

static void cal_draw(umate_app *app, umate_canvas *cv, int x, int y, int w, int h)
{
    const umate_theme *th = umate_theme_current();
    static const char *const wdays[7] = { "Su", "Mo", "Tu", "We", "Th", "Fr", "Sa" };
    int start_wday;
    int ndays;
    int d;
    int i;
    char hdr[32];

    (void)app;
    cal_ensure_now();
    umate_fill_rect(cv, x, y, w, h, th->window_bg);
    umate_fill_rect(cv, x, y, w, 34, th->panel);
    umate_draw_button(cv, x + 8, y + 5, 44, 24, "<", false, false);
    (void)snprintf(hdr, sizeof(hdr), "%04d - %02d", view_year, view_month + 1);
    umate_draw_text(cv, x + w / 2 - 36, y + 9, hdr, th->panel_text);
    umate_draw_button(cv, x + w - 52, y + 5, 44, 24, ">", false, false);

    start_wday = calc_wday(view_year, view_month + 1, 1);

    for (i = 0; i < 7; i++)
        umate_draw_text(cv, x + 18 + i * 44, y + 46, wdays[i], th->accent);

    ndays = days_in_month(view_month, view_year);
    for (d = 1; d <= ndays; d++) {
        int slot = start_wday + d - 1;
        int col = slot % 7;
        int row = slot / 7;
        char nb[4];
        (void)snprintf(nb, sizeof(nb), "%2d", d);
        umate_draw_text(cv, x + 18 + col * 44, y + 72 + row * 28, nb, th->window_text);
    }
}

static void cal_click(umate_app *app, int rx, int ry, int btn, bool dbl)
{
    (void)btn;
    (void)dbl;
    if (ry >= 34)
        return;
    if (rx >= 8 && rx < 52) {
        if (--view_month < 0) {
            view_month = 11;
            view_year--;
        }
    } else if (rx >= app->def_w - 52) {
        if (++view_month > 11) {
            view_month = 0;
            view_year++;
        }
    }
}

void umate_calendar_register(void)
{
    memset(&cal_app, 0, sizeof(cal_app));
    cal_app.id = "calendar";
    cal_app.title = "UCalendar";
    cal_app.subtitle = "Calendar & UClock";
    cal_app.cat = UMATE_CAT_OFFICE;
    cal_app.def_w = 340;
    cal_app.def_h = 260;
    cal_app.draw_cb = cal_draw;
    cal_app.click_cb = cal_click;
    umate_app_register(&cal_app);
}
