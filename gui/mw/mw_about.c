/* ReUnix project code; not part of original Research Unix V7. */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "mw/mw_ui.h"

#define ABOUT_WIDTH 380
#define ABOUT_HEIGHT 220

static mw_app about_app;

static void about_draw(mw_app *app)
{
    mw_fill_rect(app->wid, mw_gc, 0, 0, ABOUT_WIDTH, ABOUT_HEIGHT, MW_COLOR_PANEL);
    mw_fill_rect(app->wid, mw_gc, 0, 0, ABOUT_WIDTH, 46, MW_COLOR_CARD);
    mw_fill_rect(app->wid, mw_gc, 0, 45, ABOUT_WIDTH, 2, MW_COLOR_ACCENT);
    mw_draw_text(app->wid, mw_gc, 16, 14, "ReUnix 0.0.4  (IA-32 UDE)", MW_COLOR_ACCENT);
    mw_draw_text(app->wid, mw_gc, 16, 62, "Preserving Research Unix V7.", MW_COLOR_PANEL_TEXT);
    mw_draw_text(app->wid, mw_gc, 16, 82, "Historical foundation by Dennis M. Ritchie",
                 MW_COLOR_PANEL_TEXT);
    mw_draw_text(app->wid, mw_gc, 16, 98, "and Ken Thompson.", MW_COLOR_PANEL_TEXT);
    mw_draw_text(app->wid, mw_gc, 16, 128, "Desktop: UDE on Microwindows / Nano-X",
                 MW_COLOR_MUTED);
    mw_draw_text(app->wid, mw_gc, 16, 146, "Userland: V7 + V10 commands & libraries",
                 MW_COLOR_MUTED);
    mw_draw_text(app->wid, mw_gc, 16, 176, "UDE, drivers & new apps: ReUnix project.",
                 MW_COLOR_ACCENT);
    GrFlush();
}

static void about_event(mw_app *app, GR_EVENT *event)
{
    if (event->type == GR_EVENT_TYPE_EXPOSURE && event->exposure.wid == app->wid)
        about_draw(app);
    else if (event->type == GR_EVENT_TYPE_BUTTON_DOWN && event->button.wid == app->wid)
        GrSetFocus(app->wid);
}

static void about_open(mw_app *app)
{
    app->x = 460;
    app->y = 220;
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       ABOUT_WIDTH, ABOUT_HEIGHT, MW_COLOR_PANEL))
        return;
    about_draw(app);
}

void mw_about_register(void)
{
    memset(&about_app, 0, sizeof(about_app));
    about_app.id = "about";
    about_app.title = "UAbout";
    about_app.subtitle = "System & attribution";
    about_app.open_window = about_open;
    about_app.event = about_event;
    mw_app_register(&about_app);
}
