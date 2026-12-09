/* ReUnix project code; not part of original Research Unix V7. */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "mw/mw_ui.h"

#define ABOUT_WIDTH 320
#define ABOUT_HEIGHT 190

static mw_app about_app;

static void about_draw(mw_app *app)
{
    mw_fill_rect(app->wid, mw_gc, 0, 0, ABOUT_WIDTH, ABOUT_HEIGHT, MW_COLOR_WINDOW);
    mw_fill_rect(app->wid, mw_gc, 0, 0, ABOUT_WIDTH, 42, MW_COLOR_PANEL_HI);
    mw_draw_text(app->wid, mw_gc, 12, 12, "ReUnix", GR_RGB(240, 246, 255));
    mw_draw_text(app->wid, mw_gc, 12, 52, "Research Unix V7.", MW_COLOR_TEXT);
    mw_draw_text(app->wid, mw_gc, 12, 72, "Historical foundation by Dennis M. Ritchie", MW_COLOR_TEXT);
    mw_draw_text(app->wid, mw_gc, 12, 88, "and Ken Thompson.", MW_COLOR_TEXT);
    mw_draw_text(app->wid, mw_gc, 12, 114, "Desktop shell: Microwindows / Nano-X", MW_COLOR_MUTED);
    mw_draw_text(app->wid, mw_gc, 12, 130, "IA-32, C11, V7 system calls", MW_COLOR_MUTED);
    mw_draw_text(app->wid, mw_gc, 12, 158, "Drivers and new components: ReUnix project.",
                 MW_COLOR_MUTED);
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
    app->x = 160;
    app->y = 150;
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       ABOUT_WIDTH, ABOUT_HEIGHT, MW_COLOR_WINDOW))
        return;
    about_draw(app);
}

static void about_register_app(void)
{
    memset(&about_app, 0, sizeof(about_app));
    about_app.id = "about";
    about_app.title = "About";
    about_app.open_window = about_open;
    about_app.event = about_event;
    mw_app_register(&about_app);
}

void mw_about_register(void)
{
    about_register_app();
}
