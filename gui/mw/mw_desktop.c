/* ReUnix project code; not part of original Research Unix V7.
 *
 * KDE Plasma-inspired UDE desktop shell: Breeze-Dark gradient wallpaper,
 * desktop icons, live clock/system widgets, bottom taskbar panel, quick-launch
 * dock, and Kickoff-style application launcher menu.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <v7_sys.h>

#include "mw/mw_ui.h"
#include "mw/mw_v7host.h"

#define PANEL_Y (MW_SCREEN_HEIGHT - MW_PANEL_HEIGHT)
#define MENU_BUTTON_WIDTH 92
#define QUICK_BUTTON_WIDTH 30
#define QUICK_MAX 8
#define MENU_WIDTH 276
#define MENU_HEADER_HEIGHT 32
#define MENU_ITEM_HEIGHT 36
#define MENU_PADDING 6
#define ICON_WIDTH 76
#define ICON_HEIGHT 72
#define ICON_TOP 28
#define ICON_LEFT 24
#define ICON_COL_STEP 92
#define ICON_ROW_STEP 88
#define WIDGET_X 952
#define WIDGET_W 304

typedef struct desktop_icon {
    const char *app_id;
    const char *label;
    int x;
    int y;
} desktop_icon;

static GR_WINDOW_ID desktop_window;
static GR_WINDOW_ID panel_window;
static GR_WINDOW_ID menu_window;
static bool menu_visible;
static char last_clock_text[16];
static int last_mem_pct = -1;
static int last_open_count = -1;
static desktop_icon desktop_icons[MW_MAX_APPS];
static int desktop_icon_total;
static const char *quick_ids[QUICK_MAX];
static int quick_total;

static void format_clock_hms(char *buffer, int size)
{
    time_t now = (time_t)mw_local_time(NULL);
    struct tm *parts = localtime(&now);

    if (parts == NULL) {
        (void)snprintf(buffer, (size_t)size, "00:00:00");
        return;
    }
    (void)snprintf(buffer, (size_t)size, "%02d:%02d:%02d",
                   parts->tm_hour, parts->tm_min, parts->tm_sec);
}

static int current_mem_percent(unsigned int *used_mib, unsigned int *total_mib)
{
    struct reunix_mem_info info;
    unsigned int total_kb;
    unsigned int used_kb;

    if (!mw_v7host_get_mem_info(&info) || info.usable_pages == 0U) {
        if (used_mib != NULL)
            *used_mib = 0U;
        if (total_mib != NULL)
            *total_mib = 0U;
        return 0;
    }
    total_kb = info.usable_pages * (info.page_size / 1024U);
    used_kb = info.used_pages * (info.page_size / 1024U);
    if (used_mib != NULL)
        *used_mib = used_kb / 1024U;
    if (total_mib != NULL)
        *total_mib = total_kb / 1024U;
    return (int)((used_kb * 100U) / total_kb);
}

static int count_open_apps(void)
{
    int index;
    int count = 0;

    for (index = 0; index < mw_app_count(); index++) {
        mw_app *app = mw_app_at(index);
        if (app != NULL && app->open)
            count++;
    }
    return count;
}

static void rebuild_desktop_layout(void)
{
    int index;
    int col = 0;
    int row = 0;

    desktop_icon_total = 0;
    quick_total = 0;
    for (index = 0; index < mw_app_count(); index++) {
        mw_app *app = mw_app_at(index);
        if (app == NULL || app->hidden_from_menu)
            continue;
        desktop_icons[desktop_icon_total].app_id = app->id;
        desktop_icons[desktop_icon_total].label = app->title;
        desktop_icons[desktop_icon_total].x = ICON_LEFT + col * ICON_COL_STEP;
        desktop_icons[desktop_icon_total].y = ICON_TOP + row * ICON_ROW_STEP;
        desktop_icon_total++;
        row++;
        if (row >= 6) {
            row = 0;
            col++;
        }
        if (quick_total < QUICK_MAX)
            quick_ids[quick_total++] = app->id;
    }
}

static void draw_desktop_widgets(void)
{
    static const char *const weekdays[] = {"Sunday", "Monday", "Tuesday", "Wednesday",
                                           "Thursday", "Friday", "Saturday"};
    static const char *const months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                         "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    time_t now = (time_t)mw_local_time(NULL);
    struct tm *parts = localtime(&now);
    char clock_buf[16];
    char date_buf[48];
    char mem_buf[48];
    char win_buf[48];
    unsigned int used_mib = 0;
    unsigned int total_mib = 0;
    int mem_pct = current_mem_percent(&used_mib, &total_mib);
    int open_cnt = count_open_apps();
    int bar_w;

    format_clock_hms(clock_buf, (int)sizeof(clock_buf));
    if (parts != NULL) {
        (void)snprintf(date_buf, sizeof(date_buf), "%s, %d %s %d",
                       weekdays[parts->tm_wday], parts->tm_mday,
                       months[parts->tm_mon], parts->tm_year + 1900);
    } else {
        (void)snprintf(date_buf, sizeof(date_buf), "ReUnix UTC");
    }

    /* Clock & Identity Widget. */
    mw_fill_rect(desktop_window, mw_gc, WIDGET_X, 24, WIDGET_W, 108, MW_COLOR_CARD);
    mw_frame_rect(desktop_window, mw_gc, WIDGET_X, 24, WIDGET_W, 108, MW_COLOR_CARD_BORDER);
    mw_fill_rect(desktop_window, mw_gc, WIDGET_X, 24, 4, 108, MW_COLOR_ACCENT);
    mw_draw_text(desktop_window, mw_gc, WIDGET_X + 16, 36, clock_buf, GR_RGB(240, 246, 255));
    mw_draw_text(desktop_window, mw_gc, WIDGET_X + 16, 62, date_buf, MW_COLOR_PANEL_TEXT);
    mw_draw_text(desktop_window, mw_gc, WIDGET_X + 16, 86, "root@ReUnix  (IA-32 V7)",
                 MW_COLOR_ACCENT);
    mw_draw_text(desktop_window, mw_gc, WIDGET_X + 16, 106, "UDE Desktop  •  Nano-X",
                 MW_COLOR_MUTED);

    /* System Status Widget. */
    mw_fill_rect(desktop_window, mw_gc, WIDGET_X, 146, WIDGET_W, 118, MW_COLOR_CARD);
    mw_frame_rect(desktop_window, mw_gc, WIDGET_X, 146, WIDGET_W, 118, MW_COLOR_CARD_BORDER);
    mw_fill_rect(desktop_window, mw_gc, WIDGET_X, 146, 4, 118, MW_COLOR_SUCCESS);
    mw_draw_text(desktop_window, mw_gc, WIDGET_X + 16, 158, "System Monitor",
                 MW_COLOR_PANEL_TEXT);
    (void)snprintf(mem_buf, sizeof(mem_buf), "Memory: %u / %u MiB (%d%%)",
                   used_mib, total_mib, mem_pct);
    mw_draw_text(desktop_window, mw_gc, WIDGET_X + 16, 182, mem_buf, MW_COLOR_MUTED);

    mw_fill_rect(desktop_window, mw_gc, WIDGET_X + 16, 206, WIDGET_W - 32, 10,
                 MW_COLOR_PANEL);
    bar_w = ((WIDGET_W - 32) * mem_pct) / 100;
    if (bar_w > 0)
        mw_fill_rect(desktop_window, mw_gc, WIDGET_X + 16, 206, bar_w, 10, MW_COLOR_ACCENT);
    mw_frame_rect(desktop_window, mw_gc, WIDGET_X + 16, 206, WIDGET_W - 32, 10,
                  MW_COLOR_CARD_BORDER);

    (void)snprintf(win_buf, sizeof(win_buf), "Open Windows: %d   Apps: %d",
                   open_cnt, mw_app_count());
    mw_draw_text(desktop_window, mw_gc, WIDGET_X + 16, 230, win_buf, MW_COLOR_PANEL_TEXT);
}

static void draw_wallpaper(void)
{
    int index;

    mw_draw_gradient_v(desktop_window, mw_gc, 0, 0, MW_SCREEN_WIDTH, PANEL_Y,
                       MW_COLOR_DESKTOP_DEEP, MW_COLOR_DESKTOP, 24);

    /* Subtle KDE Breeze-style geometric accents. */
    GrSetGCForeground(mw_gc, GR_RGB(28, 46, 72));
    GrFillEllipse(desktop_window, mw_gc, 760, 340, 260, 260);
    GrSetGCForeground(mw_gc, GR_RGB(34, 58, 92));
    GrFillEllipse(desktop_window, mw_gc, 820, 380, 170, 170);
    GrSetGCForeground(mw_gc, GR_RGB(24, 38, 60));
    GrEllipse(desktop_window, mw_gc, 760, 340, 290, 290);

    for (index = 0; index < MW_SCREEN_WIDTH; index += 64)
        mw_fill_rect(desktop_window, mw_gc, index, 0, 1, PANEL_Y, GR_RGB(24, 36, 56));
    for (index = 0; index < PANEL_Y; index += 64)
        mw_fill_rect(desktop_window, mw_gc, 0, index, MW_SCREEN_WIDTH, 1, GR_RGB(24, 36, 56));
}

static void draw_desktop_icon(const desktop_icon *icon)
{
    int gx = icon->x + (ICON_WIDTH - 34) / 2;
    int gy = icon->y + 4;
    int lx;

    mw_fill_rect(desktop_window, mw_gc, icon->x, icon->y, ICON_WIDTH, ICON_HEIGHT,
                 GR_RGB(24, 38, 58));
    mw_frame_rect(desktop_window, mw_gc, icon->x, icon->y, ICON_WIDTH, ICON_HEIGHT,
                  GR_RGB(48, 72, 106));
    mw_draw_icon_glyph(desktop_window, mw_gc, gx, gy, 34, icon->app_id);

    lx = icon->x + (ICON_WIDTH - mw_text_width(icon->label)) / 2;
    if (lx < icon->x + 2)
        lx = icon->x + 2;
    mw_draw_text_limited(desktop_window, mw_gc, lx, icon->y + 46, icon->label,
                         (ICON_WIDTH - 4) / mw_char_width, MW_COLOR_PANEL_TEXT);
}

static void draw_desktop(void)
{
    int index;

    rebuild_desktop_layout();
    draw_wallpaper();
    for (index = 0; index < desktop_icon_total; index++)
        draw_desktop_icon(&desktop_icons[index]);
    draw_desktop_widgets();
    GrFlush();
}

static void draw_panel(void)
{
    GR_WINDOW_ID focused = GrGetFocus();
    char tray_buf[32];
    int mem_pct = current_mem_percent(NULL, NULL);
    int x;
    int index;

    format_clock_hms(last_clock_text, (int)sizeof(last_clock_text));
    last_mem_pct = mem_pct;
    last_open_count = count_open_apps();

    mw_fill_rect(panel_window, mw_gc, 0, 0, MW_SCREEN_WIDTH, MW_PANEL_HEIGHT, MW_COLOR_PANEL);
    mw_fill_rect(panel_window, mw_gc, 0, 0, MW_SCREEN_WIDTH, 2, MW_COLOR_ACCENT);

    /* K-Menu Application Launcher button. */
    mw_draw_button(panel_window, mw_gc, 6, 5, MENU_BUTTON_WIDTH, MW_PANEL_HEIGHT - 10,
                   "ReUnix", menu_visible, menu_visible);
    x = 6 + MENU_BUTTON_WIDTH + 8;

    /* Quick-launch pinned icons. */
    for (index = 0; index < quick_total; index++) {
        mw_fill_rect(panel_window, mw_gc, x, 5, QUICK_BUTTON_WIDTH, MW_PANEL_HEIGHT - 10,
                     MW_COLOR_PANEL_HI);
        mw_frame_rect(panel_window, mw_gc, x, 5, QUICK_BUTTON_WIDTH, MW_PANEL_HEIGHT - 10,
                      MW_COLOR_CARD_BORDER);
        mw_draw_icon_glyph(panel_window, mw_gc, x + 5, 9, 20, quick_ids[index]);
        x += QUICK_BUTTON_WIDTH + 4;
    }

    mw_fill_rect(panel_window, mw_gc, x + 2, 6, 1, MW_PANEL_HEIGHT - 12,
                 MW_COLOR_CARD_BORDER);
    x += 8;

    /* Dynamic open window taskbar. */
    for (index = 0; index < mw_app_count(); index++) {
        mw_app *app = mw_app_at(index);
        int width;

        if (app == NULL || !app->open)
            continue;
        width = mw_text_width(app->title) + 22;
        if (width < 80)
            width = 80;
        if (width > 140)
            width = 140;
        if (x + width > MW_SCREEN_WIDTH - 190)
            break;
        mw_draw_button(panel_window, mw_gc, x, 5, width, MW_PANEL_HEIGHT - 10,
                       app->title, focused == app->wid, focused == app->wid);
        x += width + 4;
    }

    /* System tray (Mem % + clock). */
    (void)snprintf(tray_buf, sizeof(tray_buf), "MEM %d%%  %s", mem_pct, last_clock_text);
    mw_draw_text_right(panel_window, mw_gc, MW_SCREEN_WIDTH - 12, 11, tray_buf,
                       MW_COLOR_PANEL_TEXT);
    GrFlush();
}

static int menu_height_px(void)
{
    int index;
    int count = 0;

    for (index = 0; index < mw_app_count(); index++) {
        mw_app *app = mw_app_at(index);
        if (app != NULL && !app->hidden_from_menu)
            count++;
    }
    if (count < 1)
        count = 1;
    return MENU_HEADER_HEIGHT + count * MENU_ITEM_HEIGHT + MENU_PADDING * 2;
}

static void draw_menu(void)
{
    int height = menu_height_px();
    int y = MENU_HEADER_HEIGHT + MENU_PADDING;
    int index;

    mw_fill_rect(menu_window, mw_gc, 0, 0, MENU_WIDTH, height, MW_COLOR_MENU);
    mw_fill_rect(menu_window, mw_gc, 0, 0, MENU_WIDTH, MENU_HEADER_HEIGHT, MW_COLOR_PANEL);
    mw_draw_text(menu_window, mw_gc, 12, 8, "ReUnix Applications", MW_COLOR_ACCENT);
    mw_frame_rect(menu_window, mw_gc, 0, 0, MENU_WIDTH, height, MW_COLOR_ACCENT);

    for (index = 0; index < mw_app_count(); index++) {
        mw_app *app = mw_app_at(index);
        const char *sub;

        if (app == NULL || app->hidden_from_menu)
            continue;
        mw_draw_icon_glyph(menu_window, mw_gc, 12, y + 6, 22, app->id);
        mw_draw_text(menu_window, mw_gc, 44, y + 3, app->title, MW_COLOR_MENU_TEXT);
        sub = (app->subtitle != NULL) ? app->subtitle : "ReUnix Desktop App";
        mw_draw_text_limited(menu_window, mw_gc, 44, y + 18, sub, 27, MW_COLOR_MUTED);
        mw_fill_rect(menu_window, mw_gc, 10, y + MENU_ITEM_HEIGHT - 1, MENU_WIDTH - 20, 1,
                     MW_COLOR_PANEL_HI);
        y += MENU_ITEM_HEIGHT;
    }
    GrFlush();
}

static int menu_entry_at(int y)
{
    int index;
    int visible = 0;
    int item = (y - MENU_HEADER_HEIGHT - MENU_PADDING) / MENU_ITEM_HEIGHT;

    if (y < MENU_HEADER_HEIGHT + MENU_PADDING || item < 0)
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
    int height;

    if (visible == menu_visible)
        return;
    menu_visible = visible;
    if (visible) {
        height = menu_height_px();
        GrMoveWindow(menu_window, 6, PANEL_Y - height - 4);
        GrResizeWindow(menu_window, MENU_WIDTH, height);
        GrRaiseWindow(panel_window);
        GrMapWindow(menu_window);
        GrRaiseWindow(menu_window);
        draw_menu();
    } else {
        GrUnmapWindow(menu_window);
    }
    draw_panel();
}

static int quick_launch_at(int x)
{
    int cursor = 6 + MENU_BUTTON_WIDTH + 8;
    int index;

    for (index = 0; index < quick_total; index++) {
        if (x >= cursor && x < cursor + QUICK_BUTTON_WIDTH)
            return index;
        cursor += QUICK_BUTTON_WIDTH + 4;
    }
    return -1;
}

static int taskbar_app_at(int x)
{
    int cursor = 6 + MENU_BUTTON_WIDTH + 8 + quick_total * (QUICK_BUTTON_WIDTH + 4) + 8;
    int index;

    for (index = 0; index < mw_app_count(); index++) {
        mw_app *app = mw_app_at(index);
        int width;

        if (app == NULL || !app->open)
            continue;
        width = mw_text_width(app->title) + 22;
        if (width < 80)
            width = 80;
        if (width > 140)
            width = 140;
        if (x >= cursor && x < cursor + width)
            return index;
        cursor += width + 4;
    }
    return -1;
}

static int desktop_icon_at(int x, int y)
{
    int index;

    for (index = 0; index < desktop_icon_total; index++) {
        if (x >= desktop_icons[index].x && x < desktop_icons[index].x + ICON_WIDTH &&
            y >= desktop_icons[index].y && y < desktop_icons[index].y + ICON_HEIGHT)
            return index;
    }
    return -1;
}

void mw_desktop_init(void)
{
    GR_WM_PROPERTIES properties;
    int height = menu_height_px();

    rebuild_desktop_layout();

    desktop_window = GrNewWindowEx(GR_WM_PROPS_NODECORATE | GR_WM_PROPS_NOFOCUS |
                                   GR_WM_PROPS_NOMOVE | GR_WM_PROPS_NORAISE,
                                   "Desktop", GR_ROOT_WINDOW_ID, 0, 0, MW_SCREEN_WIDTH,
                                   PANEL_Y, MW_COLOR_DESKTOP);
    panel_window = GrNewWindowEx(GR_WM_PROPS_NODECORATE | GR_WM_PROPS_NOFOCUS |
                                 GR_WM_PROPS_NOMOVE | GR_WM_PROPS_NORAISE,
                                 "Panel", GR_ROOT_WINDOW_ID, 0, PANEL_Y, MW_SCREEN_WIDTH,
                                 MW_PANEL_HEIGHT, MW_COLOR_PANEL);
    menu_window = GrNewWindowEx(GR_WM_PROPS_NODECORATE | GR_WM_PROPS_NOFOCUS |
                                GR_WM_PROPS_NOMOVE | GR_WM_PROPS_NORAISE,
                                "Menu", GR_ROOT_WINDOW_ID, 6, PANEL_Y - height - 4,
                                MENU_WIDTH, height, MW_COLOR_MENU);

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

    GrMapWindow(desktop_window);
    GrMapWindow(panel_window);
    GrMapWindow(menu_window);
    GrUnmapWindow(menu_window);
    draw_desktop();
    draw_panel();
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
    if (desktop_window != 0) {
        draw_desktop_widgets();
        GrFlush();
    }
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
                mw_app_launch(desktop_icons[icon].app_id);
        } else if (wid == panel_window) {
            int x = event->button.x;
            if (x < 6 + MENU_BUTTON_WIDTH + 4) {
                menu_show(!menu_visible);
            } else {
                int quick = quick_launch_at(x);
                if (quick >= 0) {
                    menu_show(false);
                    mw_app_launch(quick_ids[quick]);
                } else {
                    int index = taskbar_app_at(x);
                    menu_show(false);
                    if (index >= 0)
                        mw_app_focus(mw_app_at(index));
                }
            }
        } else if (wid == menu_window) {
            int index = menu_entry_at(event->button.y);
            if (index >= 0) {
                menu_show(false);
                mw_app_launch(mw_app_at(index)->id);
            }
        } else {
            menu_show(false);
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
    char clock_buf[16];
    int mem_pct = current_mem_percent(NULL, NULL);
    int open_cnt = count_open_apps();

    format_clock_hms(clock_buf, (int)sizeof(clock_buf));
    if (strcmp(clock_buf, last_clock_text) != 0 ||
        mem_pct != last_mem_pct ||
        open_cnt != last_open_count) {
        draw_panel();
        draw_desktop_widgets();
        GrFlush();
    }
}
