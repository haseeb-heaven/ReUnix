/* ReUnix project code; not part of original Research Unix V7.
 *
 * Desktop shell: wallpaper, desktop icons, top panel, launcher menu and
 * taskbar.  The panel is a decoration-free root window owned by this
 * process; application windows are managed by the built-in NanoWM.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <v7_sys.h>

#include "mw/mw_ui.h"

#define MENU_WIDTH 156
#define MENU_ITEM_HEIGHT 22
#define MENU_PADDING 4
#define PANEL_BUTTON_WIDTH 72
#define ICON_WIDTH 54
#define ICON_HEIGHT 52
#define ICON_TOP 52
#define ICON_LEFT 18
#define ICON_SPACING 58
#define ICON_MAX 6

typedef struct desktop_icon {
    const char *app_id;
    const char *label;
    const char *glyph;
    int x;
    int y;
} desktop_icon;

static GR_WINDOW_ID desktop_window;
static GR_WINDOW_ID panel_window;
static GR_WINDOW_ID menu_window;
static bool menu_visible;
static int menu_items;
static char panel_clock[8];
static int panel_open_count = -1;

static desktop_icon icons[ICON_MAX] = {
    {"terminal", "Terminal", ">_", 0, 0},
    {"files", "Files", "[]", 0, 0},
    {"editor", "Editor", "A", 0, 0},
    {"clock", "Clock", "o", 0, 0},
    {"about", "About", "i", 0, 0},
};

static int desktop_icon_count(void)
{
    return 5;
}

static void format_panel_clock(char *buffer, int size)
{
    int32_t now = mw_local_time(NULL);
    int hour = (int)((now / 3600) % 24);
    int minute = (int)((now / 60) % 60);

    (void)snprintf(buffer, (size_t)size, "%02d:%02d", hour, minute);
}

static GR_COLOR blend_color(GR_COLOR from, GR_COLOR to, int step, int steps)
{
    /* GR_RGB packs as 0xAABBGGRR, so red is the low byte. */
    int fr = from & 0xff;
    int fg = (from >> 8) & 0xff;
    int fb = (from >> 16) & 0xff;
    int tr = to & 0xff;
    int tg = (to >> 8) & 0xff;
    int tb = (to >> 16) & 0xff;

    if (steps <= 0)
        return from;
    return GR_RGB((fr * (steps - step) + tr * step) / steps,
                  (fg * (steps - step) + tg * step) / steps,
                  (fb * (steps - step) + tb * step) / steps);
}

static void draw_wallpaper(void)
{
    int band;
    int index;

    mw_fill_rect(desktop_window, mw_gc, 0, 0, MW_SCREEN_WIDTH, MW_SCREEN_HEIGHT,
                 MW_COLOR_DESKTOP);
    for (band = 0; band < 18; band++) {
        GR_COLOR color = blend_color(MW_COLOR_DESKTOP_DEEP, MW_COLOR_DESKTOP, band, 18);
        mw_fill_rect(desktop_window, mw_gc, 0, band * 40, MW_SCREEN_WIDTH, 40, color);
    }

    /* Faint grid to give the desktop depth without an image decoder. */
    for (index = 0; index < MW_SCREEN_WIDTH; index += 32)
        mw_fill_rect(desktop_window, mw_gc, index, MW_PANEL_HEIGHT, 1,
                     MW_SCREEN_HEIGHT - MW_PANEL_HEIGHT, blend_color(MW_COLOR_DESKTOP,
                                                                    MW_COLOR_DESKTOP_HI, 1,
                                                                    8));
    for (index = MW_PANEL_HEIGHT; index < MW_SCREEN_HEIGHT; index += 32)
        mw_fill_rect(desktop_window, mw_gc, 0, index, MW_SCREEN_WIDTH, 1,
                     blend_color(MW_COLOR_DESKTOP, MW_COLOR_DESKTOP_HI, 1, 8));

    /* Wordmark block on the right side of the desktop. */
    mw_fill_rect(desktop_window, mw_gc, 372, 148, 220, 116, blend_color(MW_COLOR_DESKTOP,
                                                                        MW_COLOR_DESKTOP_HI, 2,
                                                                        8));
    mw_frame_rect(desktop_window, mw_gc, 372, 148, 220, 116, blend_color(MW_COLOR_DESKTOP,
                                                                         MW_COLOR_DESKTOP_HI, 5,
                                                                         8));
    mw_draw_text(desktop_window, mw_gc, 392, 176, "ReUnix", GR_RGB(226, 234, 246));
    mw_draw_text(desktop_window, mw_gc, 392, 200, "Unix V7  IA-32", GR_RGB(150, 168, 190));
    mw_draw_text(desktop_window, mw_gc, 392, 220, "Desktop Shell", GR_RGB(150, 168, 190));
}

static void draw_icon(desktop_icon *icon)
{
    int box_x = icon->x + (ICON_WIDTH - 32) / 2;
    int box_y = icon->y;

    mw_fill_rect(desktop_window, mw_gc, box_x, box_y, 32, 26, MW_COLOR_ICON);
    mw_frame_rect(desktop_window, mw_gc, box_x, box_y, 32, 26, GR_RGB(150, 190, 235));
    mw_draw_text(desktop_window, mw_gc, box_x + 8, box_y + 6, icon->glyph,
                 GR_RGB(240, 246, 255));
    mw_draw_text(desktop_window, mw_gc, icon->x +
                 (ICON_WIDTH - mw_text_width(icon->label)) / 2, box_y + 32, icon->label,
                 GR_RGB(216, 224, 238));
}

static void draw_desktop(void)
{
    int index;

    draw_wallpaper();
    for (index = 0; index < desktop_icon_count(); index++)
        draw_icon(&icons[index]);
    GrFlush();
}

static void draw_panel_button(int x, int width, const char *label, bool active)
{
    mw_fill_rect(panel_window, mw_gc, x, 4, width, MW_PANEL_HEIGHT - 8,
                 active ? MW_COLOR_SELECT : MW_COLOR_PANEL_HI);
    mw_frame_rect(panel_window, mw_gc, x, 4, width, MW_PANEL_HEIGHT - 8,
                  active ? GR_RGB(120, 170, 235) : GR_RGB(58, 72, 96));
    mw_draw_text(panel_window, mw_gc, x + 8, 9, label, MW_COLOR_PANEL_TEXT);
}

static void draw_panel(void)
{
    GR_WINDOW_ID focused = GrGetFocus();
    int x = PANEL_BUTTON_WIDTH + 8;
    int index;

    format_panel_clock(panel_clock, (int)sizeof(panel_clock));
    mw_fill_rect(panel_window, mw_gc, 0, 0, MW_SCREEN_WIDTH, MW_PANEL_HEIGHT,
                 MW_COLOR_PANEL);
    mw_fill_rect(panel_window, mw_gc, 0, MW_PANEL_HEIGHT - 2, MW_SCREEN_WIDTH, 2,
                 MW_COLOR_ACCENT);
    draw_panel_button(4, PANEL_BUTTON_WIDTH - 8, "ReUnix", menu_visible);

    panel_open_count = 0;
    for (index = 0; index < mw_app_count(); index++) {
        mw_app *app = mw_app_at(index);
        int width;

        if (app == NULL || !app->open)
            continue;
        panel_open_count++;
        width = mw_text_width(app->title) + 16;
        if (width < 56)
            width = 56;
        if (width > 104)
            width = 104;
        if (x + width > MW_SCREEN_WIDTH - 64)
            break;
        draw_panel_button(x, width, app->title, focused == app->wid);
        x += width + 4;
    }

    mw_draw_text_right(panel_window, mw_gc, MW_SCREEN_WIDTH - 8, 9, panel_clock,
                       GR_RGB(190, 214, 236));
    GrFlush();
}

static void draw_menu(void)
{
    int index;
    int y = MENU_PADDING;

    mw_fill_rect(menu_window, mw_gc, 0, 0, MENU_WIDTH, menu_items * MENU_ITEM_HEIGHT +
                 MENU_PADDING * 2, MW_COLOR_MENU);
    mw_frame_rect(menu_window, mw_gc, 0, 0, MENU_WIDTH, menu_items * MENU_ITEM_HEIGHT +
                  MENU_PADDING * 2, GR_RGB(120, 130, 145));
    menu_items = 0;
    for (index = 0; index < mw_app_count(); index++) {
        mw_app *app = mw_app_at(index);
        if (app == NULL || app->hidden_from_menu)
            continue;
        mw_draw_text(menu_window, mw_gc, 10, y + 4, app->title, MW_COLOR_MENU_TEXT);
        mw_fill_rect(menu_window, mw_gc, 96, y + 10, 48, 1, GR_RGB(200, 204, 212));
        y += MENU_ITEM_HEIGHT;
        menu_items++;
    }
    GrFlush();
}

static int menu_entry_at(int y)
{
    int index = 0;
    int visible = 0;
    int item = (y - MENU_PADDING) / MENU_ITEM_HEIGHT;

    if (y < MENU_PADDING || item < 0)
        return -1;
    for (index = 0; index < mw_app_count(); index++) {
        mw_app *app = mw_app_at(index);
        if (app == NULL || app->hidden_from_menu)
            continue;
        if (visible == item)
            return index;
        visible++;
    }
    return -1;
}

static void menu_show(bool visible)
{
    if (visible == menu_visible)
        return;
    menu_visible = visible;
    if (visible) {
        GrRaiseWindow(panel_window);
        GrMapWindow(menu_window);
        GrRaiseWindow(menu_window);
        draw_menu();
    } else {
        GrUnmapWindow(menu_window);
    }
    draw_panel();
}

static int taskbar_app_at(int x)
{
    int cursor = PANEL_BUTTON_WIDTH + 8;
    int index;

    for (index = 0; index < mw_app_count(); index++) {
        mw_app *app = mw_app_at(index);
        int width;

        if (app == NULL || !app->open)
            continue;
        width = mw_text_width(app->title) + 16;
        if (width < 56)
            width = 56;
        if (width > 104)
            width = 104;
        if (x >= cursor && x < cursor + width)
            return index;
        cursor += width + 4;
    }
    return -1;
}

static int desktop_icon_at(int x, int y)
{
    int index;

    for (index = 0; index < desktop_icon_count(); index++) {
        if (x >= icons[index].x && x < icons[index].x + ICON_WIDTH &&
            y >= icons[index].y && y < icons[index].y + ICON_HEIGHT)
            return index;
    }
    return -1;
}

void mw_desktop_init(void)
{
    GR_WM_PROPERTIES properties;
    int index;

    desktop_window = GrNewWindowEx(GR_WM_PROPS_NODECORATE | GR_WM_PROPS_NOFOCUS |
                                   GR_WM_PROPS_NOMOVE | GR_WM_PROPS_NORAISE,
                                   "Desktop", GR_ROOT_WINDOW_ID, 0, 0, MW_SCREEN_WIDTH,
                                   MW_SCREEN_HEIGHT, MW_COLOR_DESKTOP);
    panel_window = GrNewWindowEx(GR_WM_PROPS_NODECORATE | GR_WM_PROPS_NOFOCUS |
                                 GR_WM_PROPS_NOMOVE | GR_WM_PROPS_NORAISE,
                                 "Panel", GR_ROOT_WINDOW_ID, 0, 0, MW_SCREEN_WIDTH,
                                 MW_PANEL_HEIGHT, MW_COLOR_PANEL);
    menu_window = GrNewWindowEx(GR_WM_PROPS_NODECORATE | GR_WM_PROPS_NOFOCUS |
                                GR_WM_PROPS_NOMOVE | GR_WM_PROPS_NORAISE,
                                "Menu", GR_ROOT_WINDOW_ID, 4, MW_PANEL_HEIGHT, MENU_WIDTH,
                                MENU_ITEM_HEIGHT * 5 + MENU_PADDING * 2, MW_COLOR_MENU);

    memset(&properties, 0, sizeof(properties));
    properties.flags = GR_WM_FLAGS_PROPS;
    properties.props = GR_WM_PROPS_NODECORATE | GR_WM_PROPS_NOFOCUS | GR_WM_PROPS_NOMOVE |
                       GR_WM_PROPS_NORAISE;
    GrSetWMProperties(desktop_window, &properties);
    GrSetWMProperties(panel_window, &properties);
    GrSetWMProperties(menu_window, &properties);

    GrSelectEvents(desktop_window, GR_EVENT_MASK_EXPOSURE | GR_EVENT_MASK_BUTTON_DOWN |
                                   GR_EVENT_MASK_BUTTON_UP | GR_EVENT_MASK_MOUSE_MOTION |
                                   GR_EVENT_MASK_KEY_DOWN);
    GrSelectEvents(panel_window, GR_EVENT_MASK_EXPOSURE | GR_EVENT_MASK_BUTTON_DOWN |
                                 GR_EVENT_MASK_BUTTON_UP | GR_EVENT_MASK_MOUSE_MOTION);
    GrSelectEvents(menu_window, GR_EVENT_MASK_EXPOSURE | GR_EVENT_MASK_BUTTON_DOWN |
                                GR_EVENT_MASK_BUTTON_UP | GR_EVENT_MASK_MOUSE_MOTION);

    for (index = 0; index < desktop_icon_count(); index++) {
        icons[index].x = ICON_LEFT;
        icons[index].y = ICON_TOP + index * ICON_SPACING;
    }

    GrMapWindow(desktop_window);
    GrMapWindow(panel_window);
    GrMapWindow(menu_window);
    GrUnmapWindow(menu_window);
}

void mw_desktop_raise_panel(void)
{
    if (panel_window != 0)
        GrRaiseWindow(panel_window);
}

void mw_desktop_panel_changed(void)
{
    if (panel_window != 0)
        draw_panel();
}

void mw_desktop_event(GR_EVENT *event)
{
    GR_WINDOW_ID wid;

    if (event == NULL)
        return;
    switch (event->type) {
    case GR_EVENT_TYPE_EXPOSURE:
        wid = event->exposure.wid;
        if (wid == desktop_window)
            draw_desktop();
        else if (wid == panel_window)
            draw_panel();
        else if (wid == menu_window)
            draw_menu();
        break;
    case GR_EVENT_TYPE_BUTTON_DOWN:
        wid = event->button.wid;
        if (wid == desktop_window) {
            int icon = desktop_icon_at(event->button.x, event->button.y);
            menu_show(false);
            if (icon >= 0)
                mw_app_launch(icons[icon].app_id);
        } else if (wid == panel_window) {
            int x = event->button.x;
            if (x < PANEL_BUTTON_WIDTH)
                menu_show(!menu_visible);
            else {
                int index = taskbar_app_at(x);
                if (index >= 0)
                    mw_app_focus(mw_app_at(index));
            }
        } else if (wid == menu_window) {
            int index = menu_entry_at(event->button.y);
            if (index >= 0) {
                menu_show(false);
                mw_app_launch(mw_app_at(index)->id);
            }
        }
        break;
    case GR_EVENT_TYPE_KEY_DOWN:
        if (event->keystroke.ch == MWKEY_ESCAPE)
            menu_show(false);
        break;
    default:
        break;
    }
}

void mw_desktop_tick(void)
{
    char clock[8];

    format_panel_clock(clock, (int)sizeof(clock));
    if (strcmp(clock, panel_clock) != 0)
        draw_panel();
}
