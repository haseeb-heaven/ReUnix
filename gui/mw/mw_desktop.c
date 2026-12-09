/* ReUnix project code; not part of original Research Unix V7.
 *
 * UDE desktop shell: Plasma-inspired wallpapers + image wallpaper loader,
 * live theme switcher, consistent single-click select / double-click launch
 * across desktop icons, U Launcher, and panel shortcuts, hover tooltip on the
 * ReUnix logo launcher button, and right-click context menu.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <v7_sys.h>

#include "mw/mw_auth.h"
#include "mw/mw_catalog.h"
#include "mw/mw_fs.h"
#include "mw/mw_inpututil.h"
#include "mw/mw_theme.h"
#include "mw/mw_ui.h"
#include "mw/mw_v7host.h"

#define PANEL_Y (MW_SCREEN_HEIGHT - MW_PANEL_HEIGHT)
#define MENU_BUTTON_WIDTH 38
#define QUICK_BUTTON_WIDTH 30
#define QUICK_MAX 9
#define MENU_WIDTH 460
#define MENU_H 420
#define MENU_HEADER_HEIGHT 46
#define MENU_SIDEBAR_W 120
#define MENU_ITEM_HEIGHT 32
#define MENU_FOOTER_H 34
#define MENU_PADDING 6
#define CTX_WIDTH 224
#define CTX_HEADER_H 26
#define CTX_ITEM_H 24
#define CTX_PADDING 4
#define CTX_ITEM_COUNT 12
#define CTX_HEIGHT (CTX_HEADER_H + CTX_ITEM_COUNT * CTX_ITEM_H + CTX_PADDING * 2)
#define ICON_WIDTH 96
#define ICON_HEIGHT 72
#define ICON_TOP 24
#define ICON_LEFT 20
#define ICON_COL_STEP 106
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
static GR_WINDOW_ID ctx_window;
static GR_WINDOW_ID winctx_window;
static GR_WINDOW_ID overview_window;
static GR_WINDOW_ID tooltip_window;
static bool menu_visible;
static bool ctx_visible;
static bool winctx_visible;
static bool overview_visible;
static bool tooltip_visible;
static int winctx_app_idx = -1;
static int selected_icon = -1;
static bool icon_selected[MW_MAX_APPS];
static bool drag_selecting;
static int drag_x0;
static int drag_y0;
static int drag_x1;
static int drag_y1;
static void overview_show(bool visible);

#define WINCTX_W 176
#define WINCTX_ITEM_H 22
#define WINCTX_HEADER_H 24
#define WINCTX_COUNT 9
#define WINCTX_H (WINCTX_HEADER_H + WINCTX_COUNT * WINCTX_ITEM_H + 8)

#define OV_W 640
#define OV_H 380
static int selected_menu_item = -1;
static int selected_quick_item = -1;
static int menu_category = 0;
static int menu_scroll = 0;
static char menu_search[24];
static mw_click_tracker desktop_clicks;
static mw_click_tracker menu_clicks;
static mw_click_tracker quick_clicks;
static char custom_wallpaper_path[128];
static char last_clock_text[16];
static int last_mem_pct = -1;
static int last_open_count = -1;
static desktop_icon desktop_icons[MW_MAX_APPS];
static int desktop_icon_total;
static const char *quick_ids[QUICK_MAX];
static int quick_total;

static GR_COLOR scale_color(GR_COLOR c, int num, int den)
{
    int r = (c & 0xff) * num / den;
    int g = ((c >> 8) & 0xff) * num / den;
    int b = ((c >> 16) & 0xff) * num / den;

    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    return GR_RGB(r, g, b);
}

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
    const mw_theme_palette *th = mw_theme_current();
    time_t now = (time_t)mw_local_time(NULL);
    struct tm *parts = localtime(&now);
    char clock_buf[16];
    char date_buf[48];
    char mem_buf[48];
    char win_buf[48];
    char theme_buf[48];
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
    mw_fill_rect(desktop_window, mw_gc, WIDGET_X, 24, WIDGET_W, 108, th->card);
    mw_frame_rect(desktop_window, mw_gc, WIDGET_X, 24, WIDGET_W, 108, th->card_border);
    mw_fill_rect(desktop_window, mw_gc, WIDGET_X, 24, 4, 108, th->accent);
    mw_draw_text(desktop_window, mw_gc, WIDGET_X + 16, 36, clock_buf, th->panel_text);
    mw_draw_text(desktop_window, mw_gc, WIDGET_X + 16, 62, date_buf, th->panel_text);
    {
        int cur_uid = v7_getuid();
        mw_passwd_entry uent;
        char id_buf[48];
        const char *uname = "reunix";

        if (mw_auth_find_uid(MW_AUTH_PASSWD_PATH, cur_uid, &uent))
            uname = uent.name;
        else if (cur_uid == 0)
            uname = "root";
        (void)snprintf(id_buf, sizeof(id_buf), "%s@ReUnix (uid=%d)", uname, cur_uid);
        mw_draw_text_limited(desktop_window, mw_gc, WIDGET_X + 16, 86, id_buf, 32,
                             th->accent);
    }
    (void)snprintf(theme_buf, sizeof(theme_buf), "%s | %s",
                   mw_theme_name(), mw_wallpaper_name());
    mw_draw_text_limited(desktop_window, mw_gc, WIDGET_X + 16, 106, theme_buf, 34, th->muted);

    /* UMonitor Widget. */
    mw_fill_rect(desktop_window, mw_gc, WIDGET_X, 146, WIDGET_W, 118, th->card);
    mw_frame_rect(desktop_window, mw_gc, WIDGET_X, 146, WIDGET_W, 118, th->card_border);
    mw_fill_rect(desktop_window, mw_gc, WIDGET_X, 146, 4, 118, th->accent2);
    mw_draw_text(desktop_window, mw_gc, WIDGET_X + 16, 158, "UMonitor", th->panel_text);
    (void)snprintf(mem_buf, sizeof(mem_buf), "Memory: %u / %u MiB (%d%%)",
                   used_mib, total_mib, mem_pct);
    mw_draw_text(desktop_window, mw_gc, WIDGET_X + 16, 182, mem_buf, th->muted);

    mw_fill_rect(desktop_window, mw_gc, WIDGET_X + 16, 206, WIDGET_W - 32, 10, th->panel);
    bar_w = ((WIDGET_W - 32) * mem_pct) / 100;
    if (bar_w > 0)
        mw_fill_rect(desktop_window, mw_gc, WIDGET_X + 16, 206, bar_w, 10, th->accent);
    mw_frame_rect(desktop_window, mw_gc, WIDGET_X + 16, 206, WIDGET_W - 32, 10,
                  th->card_border);

    (void)snprintf(win_buf, sizeof(win_buf), "Open Windows: %d   Apps: %d",
                   open_cnt, mw_app_count());
    mw_draw_text(desktop_window, mw_gc, WIDGET_X + 16, 230, win_buf, th->panel_text);
}

static bool try_draw_image_wallpaper(void)
{
    GR_IMAGE_ID img;
    GR_IMAGE_INFO info;
    int ox, oy, ow, oh;

    if (custom_wallpaper_path[0] == '\0')
        return false;
    img = GrLoadImageFromFile(custom_wallpaper_path, 0);
    if (img == 0)
        return false;
    memset(&info, 0, sizeof(info));
    GrGetImageInfo(img, &info);
    mw_fill_rect(desktop_window, mw_gc, 0, 0, MW_SCREEN_WIDTH, PANEL_Y,
                 mw_theme_current()->desktop_top);
    mw_wallpaper_compute_rect(info.width, info.height, MW_SCREEN_WIDTH, PANEL_Y,
                              mw_scale_index(), &ox, &oy, &ow, &oh);
    GrDrawImageToFit(desktop_window, mw_gc, ox, oy, ow, oh, img);
    GrFreeImage(img);
    return true;
}

static void draw_wallpaper(void)
{
    const mw_theme_palette *th = mw_theme_current();
    int wp = mw_wallpaper_index();
    int index;

    if (try_draw_image_wallpaper())
        return;

    if (wp == 3) {
        /* Sunset Horizon */
        mw_draw_gradient_v(desktop_window, mw_gc, 0, 0, MW_SCREEN_WIDTH, PANEL_Y,
                           GR_RGB(28, 22, 54), GR_RGB(142, 64, 78), 28);
        GrSetGCForeground(mw_gc, GR_RGB(236, 146, 76));
        GrFillEllipse(desktop_window, mw_gc, 740, 440, 140, 140);
        GrSetGCForeground(mw_gc, GR_RGB(196, 86, 82));
        GrEllipse(desktop_window, mw_gc, 740, 440, 220, 220);
        mw_fill_rect(desktop_window, mw_gc, 0, 500, MW_SCREEN_WIDTH, PANEL_Y - 500,
                     GR_RGB(22, 18, 42));
        return;
    }

    mw_draw_gradient_v(desktop_window, mw_gc, 0, 0, MW_SCREEN_WIDTH, PANEL_Y,
                       th->desktop_top, th->desktop_bottom, 28);

    if (wp == 0) {
        /* Plasma 6-inspired Nexus Wave */
        GR_POINT poly1[4] = {{340, PANEL_Y}, {820, 120}, {1280, 220}, {1280, PANEL_Y}};
        GR_POINT poly2[4] = {{480, PANEL_Y}, {940, 200}, {1280, 340}, {1280, PANEL_Y}};

        GrSetGCForeground(mw_gc, scale_color(th->select, 7, 10));
        GrFillPoly(desktop_window, mw_gc, 4, poly1);
        GrSetGCForeground(mw_gc, scale_color(th->accent, 5, 10));
        GrFillPoly(desktop_window, mw_gc, 4, poly2);
        GrSetGCForeground(mw_gc, scale_color(th->desktop_bottom, 12, 10));
        GrFillEllipse(desktop_window, mw_gc, 760, 340, 230, 230);
        GrSetGCForeground(mw_gc, th->accent);
        GrEllipse(desktop_window, mw_gc, 760, 340, 260, 260);
    } else if (wp == 1) {
        /* Aurora Peaks */
        GR_POINT m1[3] = {{220, PANEL_Y}, {560, 270}, {900, PANEL_Y}};
        GR_POINT m2[3] = {{580, PANEL_Y}, {960, 210}, {1280, PANEL_Y}};
        GR_POINT m3[3] = {{0, PANEL_Y}, {320, 360}, {660, PANEL_Y}};

        GrSetGCForeground(mw_gc, scale_color(th->accent2, 5, 10));
        GrFillEllipse(desktop_window, mw_gc, 720, 180, 360, 90);
        GrSetGCForeground(mw_gc, scale_color(th->desktop_top, 13, 10));
        GrFillPoly(desktop_window, mw_gc, 3, m1);
        GrSetGCForeground(mw_gc, scale_color(th->select, 6, 10));
        GrFillPoly(desktop_window, mw_gc, 3, m2);
        GrSetGCForeground(mw_gc, scale_color(th->panel, 11, 10));
        GrFillPoly(desktop_window, mw_gc, 3, m3);
    } else if (wp == 4) {
        /* ReUnix Emblem */
        mw_fill_rect(desktop_window, mw_gc, 520, 210, 240, 240, th->card);
        mw_frame_rect(desktop_window, mw_gc, 520, 210, 240, 240, th->accent);
        mw_draw_reunix_logo(desktop_window, mw_gc, 592, 242, 96);
        mw_draw_text(desktop_window, mw_gc, 566, 358, "ReUnix  IA-32", th->panel_text);
        mw_draw_text(desktop_window, mw_gc, 558, 384, "Research Unix V7", th->accent);
    } else {
        /* Flow Grid */
        GrSetGCForeground(mw_gc, scale_color(th->desktop_bottom, 12, 10));
        GrFillEllipse(desktop_window, mw_gc, 760, 340, 260, 260);
        GrSetGCForeground(mw_gc, scale_color(th->select, 7, 10));
        GrFillEllipse(desktop_window, mw_gc, 820, 380, 170, 170);
        GrSetGCForeground(mw_gc, th->accent);
        GrEllipse(desktop_window, mw_gc, 760, 340, 290, 290);
        for (index = 0; index < MW_SCREEN_WIDTH; index += 64)
            mw_fill_rect(desktop_window, mw_gc, index, 0, 1, PANEL_Y,
                         scale_color(th->desktop_bottom, 9, 10));
        for (index = 0; index < PANEL_Y; index += 64)
            mw_fill_rect(desktop_window, mw_gc, 0, index, MW_SCREEN_WIDTH, 1,
                         scale_color(th->desktop_bottom, 9, 10));
    }
}

static void draw_desktop_icon(int idx)
{
    const mw_theme_palette *th = mw_theme_current();
    const desktop_icon *icon = &desktop_icons[idx];
    bool sel = (idx == selected_icon) || (idx >= 0 && idx < MW_MAX_APPS && icon_selected[idx]);
    int gx = icon->x + (ICON_WIDTH - 34) / 2;
    int gy = icon->y + 4;
    int lx;

    mw_fill_rect(desktop_window, mw_gc, icon->x, icon->y, ICON_WIDTH, ICON_HEIGHT,
                 sel ? th->select : th->card);
    if (!sel) {
        mw_fill_rect(desktop_window, mw_gc, icon->x + 1, icon->y + 1,
                     ICON_WIDTH - 2, 2, th->panel_hi);
    }
    mw_frame_rect(desktop_window, mw_gc, icon->x, icon->y, ICON_WIDTH, ICON_HEIGHT,
                  sel ? th->accent : th->card_border);
    if (sel) {
        mw_frame_rect(desktop_window, mw_gc, icon->x + 1, icon->y + 1,
                      ICON_WIDTH - 2, ICON_HEIGHT - 2, GR_RGB(255, 255, 255));
    }
    mw_draw_icon_glyph(desktop_window, mw_gc, gx, gy, 34, icon->app_id);

    mw_fill_rect(desktop_window, mw_gc, icon->x + 4, icon->y + 44, ICON_WIDTH - 8, 18,
                 sel ? th->select : th->panel);
    lx = icon->x + (ICON_WIDTH - mw_text_width(icon->label)) / 2;
    if (lx < icon->x + 4)
        lx = icon->x + 4;
    mw_draw_text_limited(desktop_window, mw_gc, lx, icon->y + 45, icon->label,
                         (ICON_WIDTH - 8) / mw_char_width,
                         sel ? th->select_text : th->panel_text);
}

static void draw_desktop(void)
{
    int index;

    rebuild_desktop_layout();
    draw_wallpaper();
    for (index = 0; index < desktop_icon_total; index++)
        draw_desktop_icon(index);
    draw_desktop_widgets();
    if (drag_selecting) {
        const mw_theme_palette *th = mw_theme_current();
        int rx = drag_x0 < drag_x1 ? drag_x0 : drag_x1;
        int ry = drag_y0 < drag_y1 ? drag_y0 : drag_y1;
        int rw = drag_x0 < drag_x1 ? (drag_x1 - drag_x0) : (drag_x0 - drag_x1);
        int rh = drag_y0 < drag_y1 ? (drag_y1 - drag_y0) : (drag_y0 - drag_y1);
        if (rw > 2 && rh > 2) {
            mw_frame_rect(desktop_window, mw_gc, rx, ry, rw, rh, th->accent);
            mw_frame_rect(desktop_window, mw_gc, rx + 1, ry + 1, rw - 2, rh - 2,
                          GR_RGB(255, 255, 255));
        }
    }
    GrFlush();
}

static int desktop_panel_y(void)
{
    return (mw_wm()->panel_pos == MW_PANEL_TOP) ? 0 : PANEL_Y;
}

static int desktop_area_y(void)
{
    return (mw_wm()->panel_pos == MW_PANEL_TOP) ? MW_PANEL_HEIGHT : 0;
}

static void panel_controls_layout(int *ws_x, int *ov_x, int *show_x, int *task_x)
{
    int cur = 6 + MENU_BUTTON_WIDTH + 8 + quick_total * (QUICK_BUTTON_WIDTH + 4) + 8;
    int ws_cnt = mw_wm()->workspace_count;

    if (ws_cnt < 1)
        ws_cnt = 1;
    if (ws_cnt > MW_WM_MAX_WORKSPACES)
        ws_cnt = MW_WM_MAX_WORKSPACES;
    if (ws_x != NULL)
        *ws_x = cur;
    cur += ws_cnt * 24 + 4;
    if (ov_x != NULL)
        *ov_x = cur;
    cur += 32;
    if (show_x != NULL)
        *show_x = cur;
    cur += 30;
    if (task_x != NULL)
        *task_x = cur;
}

static int collect_taskbar_apps(int *out_indices, int cap)
{
    const mw_wm_state *wm = mw_wm();
    int count = 0;
    int i;

    for (i = 0; i < mw_app_count() && count < cap; i++) {
        mw_app *app = mw_app_at(i);
        const mw_wm_window *w = mw_wm_find_const(wm, i);

        if (app == NULL || !app->open || w == NULL)
            continue;
        if (!w->sticky && w->workspace != wm->current_workspace)
            continue;
        out_indices[count++] = i;
    }
    return count;
}

static void draw_panel(void)
{
    const mw_theme_palette *th = mw_theme_current();
    const mw_wm_state *wm = mw_wm();
    char tray_buf[32];
    int mem_pct = current_mem_percent(NULL, NULL);
    int ws_x, ov_x, show_x, task_x;
    int task_ids[MW_MAX_APPS];
    int task_total;
    int task_right = MW_SCREEN_WIDTH - 176;
    int avail_w;
    int slot_w = 112;
    int max_slots;
    int scroll;
    int x;
    int index;

    format_clock_hms(last_clock_text, (int)sizeof(last_clock_text));
    last_mem_pct = mem_pct;
    last_open_count = count_open_apps();

    mw_fill_rect(panel_window, mw_gc, 0, 0, MW_SCREEN_WIDTH, MW_PANEL_HEIGHT, th->panel);
    mw_fill_rect(panel_window, mw_gc, 0,
                 wm->panel_pos == MW_PANEL_TOP ? MW_PANEL_HEIGHT - 2 : 0,
                 MW_SCREEN_WIDTH, 2, th->accent);

    /* ReUnix logo launcher button (no text label). */
    mw_fill_rect(panel_window, mw_gc, 6, 5, MENU_BUTTON_WIDTH, MW_PANEL_HEIGHT - 10,
                 menu_visible ? th->select : th->panel_hi);
    mw_frame_rect(panel_window, mw_gc, 6, 5, MENU_BUTTON_WIDTH, MW_PANEL_HEIGHT - 10,
                  menu_visible ? th->accent : th->card_border);
    mw_draw_reunix_logo(panel_window, mw_gc, 14, 8, 22);
    x = 6 + MENU_BUTTON_WIDTH + 8;

    /* Quick-launch pinned shortcuts (single-click select, double-click launch). */
    for (index = 0; index < quick_total; index++) {
        bool qsel = (index == selected_quick_item);
        mw_fill_rect(panel_window, mw_gc, x, 5, QUICK_BUTTON_WIDTH, MW_PANEL_HEIGHT - 10,
                     qsel ? th->select : th->panel_hi);
        mw_frame_rect(panel_window, mw_gc, x, 5, QUICK_BUTTON_WIDTH, MW_PANEL_HEIGHT - 10,
                      qsel ? th->accent : th->card_border);
        mw_draw_icon_glyph(panel_window, mw_gc, x + 5, 9, 20, quick_ids[index]);
        x += QUICK_BUTTON_WIDTH + 4;
    }

    mw_fill_rect(panel_window, mw_gc, x + 2, 6, 1, MW_PANEL_HEIGHT - 12, th->card_border);
    panel_controls_layout(&ws_x, &ov_x, &show_x, &task_x);

    /* Virtual Desktop Workspace Switcher [1..N]. */
    for (index = 0; index < wm->workspace_count; index++) {
        char wlbl[4];
        (void)snprintf(wlbl, sizeof(wlbl), "%d", index + 1);
        mw_draw_button(panel_window, mw_gc, ws_x + index * 24, 6, 22, MW_PANEL_HEIGHT - 12,
                       wlbl, wm->current_workspace == index, wm->current_workspace == index);
    }

    /* Window Overview [OV] and Show Desktop [D] buttons. */
    mw_draw_button(panel_window, mw_gc, ov_x, 6, 28, MW_PANEL_HEIGHT - 12, "OV",
                   overview_visible, overview_visible);
    mw_draw_button(panel_window, mw_gc, show_x, 6, 24, MW_PANEL_HEIGHT - 12, "D",
                   wm->show_desktop_active, wm->show_desktop_active);

    /* Dynamic open window taskbar with overflow scroll controls. */
    task_total = collect_taskbar_apps(task_ids, MW_MAX_APPS);
    avail_w = task_right - task_x;
    if (task_total * (slot_w + 4) > avail_w) {
        max_slots = (avail_w - 44) / (slot_w + 4);
        if (max_slots < 1)
            max_slots = 1;
        scroll = mw_wm_taskbar_scroll(mw_wm(), 0, task_total, max_slots);
        mw_draw_button(panel_window, mw_gc, task_x, 6, 18, MW_PANEL_HEIGHT - 12, "<",
                       false, scroll > 0);
        mw_draw_button(panel_window, mw_gc, task_right - 20, 6, 18, MW_PANEL_HEIGHT - 12, ">",
                       false, scroll + max_slots < task_total);
        x = task_x + 22;
    } else {
        max_slots = task_total;
        scroll = 0;
        mw_wm()->taskbar_scroll = 0;
        x = task_x;
    }

    for (index = 0; index < max_slots && scroll + index < task_total; index++) {
        int app_idx = task_ids[scroll + index];
        mw_app *app = mw_app_at(app_idx);
        const mw_wm_window *w = mw_wm_find_const(wm, app_idx);
        char lbl[24];
        bool active = (wm->active_id == app_idx && w != NULL && !w->minimized);
        int bar_y = (wm->panel_pos == MW_PANEL_TOP) ? 5 : (MW_PANEL_HEIGHT - 8);

        if (w != NULL && w->minimized)
            (void)snprintf(lbl, sizeof(lbl), "[%s]", app->title);
        else
            (void)snprintf(lbl, sizeof(lbl), "%s", app->title);
        lbl[13] = '\0';
        mw_draw_button(panel_window, mw_gc, x, 5, slot_w, MW_PANEL_HEIGHT - 10,
                       lbl, active, false);
        mw_fill_rect(panel_window, mw_gc, x + 3, bar_y, slot_w - 6, 3,
                     active ? th->accent : th->card_border);
        x += slot_w + 4;
    }

    /* Plasma 6-style System Tray pill (Settings badge, MEM %, clickable clock). */
    mw_fill_rect(panel_window, mw_gc, MW_SCREEN_WIDTH - 174, 5, 168, MW_PANEL_HEIGHT - 10,
                 th->card);
    mw_frame_rect(panel_window, mw_gc, MW_SCREEN_WIDTH - 174, 5, 168, MW_PANEL_HEIGHT - 10,
                  th->card_border);
    mw_draw_button(panel_window, mw_gc, MW_SCREEN_WIDTH - 170, 7, 30, MW_PANEL_HEIGHT - 14,
                   "Cfg", false, false);
    (void)snprintf(tray_buf, sizeof(tray_buf), "%d%% %s", mem_pct, last_clock_text);
    mw_draw_text_right(panel_window, mw_gc, MW_SCREEN_WIDTH - 12, 11, tray_buf,
                       th->panel_text);
    GrFlush();
}

static void tooltip_show(bool visible)
{
    const mw_theme_palette *th = mw_theme_current();

    if (visible == tooltip_visible)
        return;
    tooltip_visible = visible;
    if (visible) {
        GrMapWindow(tooltip_window);
        GrRaiseWindow(tooltip_window);
        mw_fill_rect(tooltip_window, mw_gc, 0, 0, 236, 24, th->panel);
        mw_frame_rect(tooltip_window, mw_gc, 0, 0, 236, 24, th->accent);
        mw_draw_text(tooltip_window, mw_gc, 8, 4, "ReUnix Application Launcher",
                     th->panel_text);
        GrFlush();
    } else {
        GrUnmapWindow(tooltip_window);
    }
}

#define MENU_VISIBLE_ROWS 10

static int menu_height_px(void)
{
    return MENU_H;
}

static void menu_show(bool visible);

static void menu_launch_entry(const mw_catalog_entry *entry)
{
    if (entry == NULL)
        return;
    menu_show(false);
    if (entry->is_cli)
        mw_terminal_run_command(entry->launch_cmd);
    else if (strcmp(entry->launch_cmd, "taskmgr") == 0)
        mw_sysmon_open_processes();
    else
        mw_app_launch(entry->launch_cmd);
}

static void draw_menu(void)
{
    const mw_catalog_entry *items[64];
    const mw_theme_palette *th = mw_theme_current();
    int total;
    int max_scroll;
    int y = MENU_HEADER_HEIGHT + MENU_PADDING;
    int index;
    int row;
    char search_buf[36];

    total = mw_catalog_query(menu_category, menu_search, items, 64);
    if (total > 64)
        total = 64;
    max_scroll = total > MENU_VISIBLE_ROWS ? (total - MENU_VISIBLE_ROWS) : 0;
    if (menu_scroll > max_scroll)
        menu_scroll = max_scroll;
    if (menu_scroll < 0)
        menu_scroll = 0;

    mw_fill_rect(menu_window, mw_gc, 0, 0, MENU_WIDTH, MENU_H, th->menu);
    mw_fill_rect(menu_window, mw_gc, 0, 0, MENU_WIDTH, MENU_HEADER_HEIGHT, th->panel);
    mw_draw_reunix_logo(menu_window, mw_gc, 12, 11, 24);
    mw_draw_text(menu_window, mw_gc, 44, 15, "ReUnix UDE", th->accent);

    /* Live search bar */
    mw_fill_rect(menu_window, mw_gc, 168, 10, MENU_WIDTH - 180, 26, th->card);
    mw_frame_rect(menu_window, mw_gc, 168, 10, MENU_WIDTH - 180, 26, th->accent);
    if (menu_search[0] != '\0')
        (void)snprintf(search_buf, sizeof(search_buf), "Search: %s_", menu_search);
    else
        (void)snprintf(search_buf, sizeof(search_buf), "Search apps & Unix tools...");
    mw_draw_text_limited(menu_window, mw_gc, 176, 15, search_buf, 32,
                         menu_search[0] ? th->panel_text : th->muted);

    /* Left Category Sidebar (MATE-style unified categories) */
    mw_fill_rect(menu_window, mw_gc, 1, MENU_HEADER_HEIGHT, MENU_SIDEBAR_W,
                 MENU_H - MENU_HEADER_HEIGHT - MENU_FOOTER_H, th->panel_hi);
    for (index = 0; index < MW_CAT_COUNT; index++) {
        int cy = MENU_HEADER_HEIGHT + 10 + index * 34;
        bool csel = (menu_category == index);
        mw_draw_button(menu_window, mw_gc, 8, cy, MENU_SIDEBAR_W - 16, 28,
                       mw_catalog_category_name((mw_catalog_category)index), csel, csel);
    }

    /* Right Unified App & Utility List */
    for (row = 0; row < MENU_VISIBLE_ROWS && menu_scroll + row < total; row++) {
        int idx = menu_scroll + row;
        const mw_catalog_entry *entry = items[idx];
        char sub[48];
        bool msel = (idx == selected_menu_item);

        if (msel) {
            mw_fill_rect(menu_window, mw_gc, MENU_SIDEBAR_W + 4, y,
                         MENU_WIDTH - MENU_SIDEBAR_W - 10, MENU_ITEM_HEIGHT - 1, th->select);
            mw_fill_rect(menu_window, mw_gc, MENU_SIDEBAR_W + 4, y, 3,
                         MENU_ITEM_HEIGHT - 1, th->accent);
        }
        mw_draw_icon_glyph(menu_window, mw_gc, MENU_SIDEBAR_W + 12, y + 5, 22,
                           entry->icon_id);
        mw_draw_text(menu_window, mw_gc, MENU_SIDEBAR_W + 42, y + 2,
                     entry->display_name, msel ? th->select_text : th->menu_text);
        if (entry->is_cli) {
            mw_draw_text(menu_window, mw_gc, MENU_WIDTH - 48, y + 2, "[CLI]",
                         msel ? th->select_text : th->accent);
            (void)snprintf(sub, sizeof(sub), "%s - %s",
                           entry->exec_path, entry->description);
        } else {
            (void)snprintf(sub, sizeof(sub), "%s", entry->description);
        }
        mw_draw_text_limited(menu_window, mw_gc, MENU_SIDEBAR_W + 42, y + 16, sub, 34,
                             msel ? th->select_text : th->muted);
        mw_fill_rect(menu_window, mw_gc, MENU_SIDEBAR_W + 10, y + MENU_ITEM_HEIGHT - 1,
                     MENU_WIDTH - MENU_SIDEBAR_W - 20, 1, th->panel_hi);
        y += MENU_ITEM_HEIGHT;
    }
    if (total == 0)
        mw_draw_text(menu_window, mw_gc, MENU_SIDEBAR_W + 20, MENU_HEADER_HEIGHT + 24,
                     "No matching applications.", th->muted);

    /* Bottom Kickoff Footer */
    mw_fill_rect(menu_window, mw_gc, 0, MENU_H - MENU_FOOTER_H, MENU_WIDTH,
                 MENU_FOOTER_H, th->panel);
    mw_draw_button(menu_window, mw_gc, 10, MENU_H - 29, 106, 24, "USettings", false, false);
    mw_draw_button(menu_window, mw_gc, 124, MENU_H - 29, 106, 24, "UMonitor", false, false);
    mw_draw_button(menu_window, mw_gc, 238, MENU_H - 29, 120, 24, "Show Desktop", false, false);
    mw_frame_rect(menu_window, mw_gc, 0, 0, MENU_WIDTH, MENU_H, th->accent);
    GrFlush();
}

static const mw_catalog_entry *menu_entry_at(int x, int y, int *out_idx)
{
    const mw_catalog_entry *items[64];
    int item = (y - MENU_HEADER_HEIGHT - MENU_PADDING) / MENU_ITEM_HEIGHT;
    int idx = menu_scroll + item;
    int total;

    if (x < MENU_SIDEBAR_W || y < MENU_HEADER_HEIGHT + MENU_PADDING ||
        y >= MENU_H - MENU_FOOTER_H || item < 0)
        return NULL;
    total = mw_catalog_query(menu_category, menu_search, items, 64);
    if (total > 64)
        total = 64;
    if (idx < 0 || idx >= total)
        return NULL;
    if (out_idx != NULL)
        *out_idx = idx;
    return items[idx];
}

static void menu_show(bool visible)
{
    int height;

    if (visible == menu_visible)
        return;
    menu_visible = visible;
    if (visible) {
        int my = (mw_wm()->panel_pos == MW_PANEL_TOP) ? (MW_PANEL_HEIGHT + 4)
                                                      : (PANEL_Y - height - 4);
        tooltip_show(false);
        height = menu_height_px();
        if (mw_wm()->panel_pos != MW_PANEL_TOP)
            my = PANEL_Y - height - 4;
        GrMoveWindow(menu_window, 6, my);
        GrResizeWindow(menu_window, MENU_WIDTH, height);
        GrRaiseWindow(panel_window);
        GrMapWindow(menu_window);
        GrRaiseWindow(menu_window);
        GrSetFocus(menu_window);
        draw_menu();
    } else {
        selected_menu_item = -1;
        menu_scroll = 0;
        menu_search[0] = '\0';
        menu_category = 0;
        mw_click_reset(&menu_clicks);
        GrUnmapWindow(menu_window);
    }
    draw_panel();
}

static const char *const ctx_labels[CTX_ITEM_COUNT] = {
    "New Folder",
    "New File",
    "Open Terminal Here",
    "Select All Icons",
    "Arrange Icons",
    "Change Wallpaper",
    "Desktop Settings...",
    "System Monitor",
    "Window Overview",
    "Refresh Desktop",
    "Close All Windows",
    "About ReUnix"
};

static const char *const ctx_icons[CTX_ITEM_COUNT] = {
    "files",
    "editor",
    "terminal",
    "files",
    "files",
    "viewer",
    "settings",
    "sysmon",
    "sysmon",
    "clock",
    "calc",
    "about"
};

static void draw_ctx_menu(void)
{
    const mw_theme_palette *th = mw_theme_current();
    int y = CTX_HEADER_H + CTX_PADDING;
    int index;

    mw_fill_rect(ctx_window, mw_gc, 0, 0, CTX_WIDTH, CTX_HEIGHT, th->menu);
    mw_fill_rect(ctx_window, mw_gc, 0, 0, CTX_WIDTH, CTX_HEADER_H, th->panel);
    mw_draw_text(ctx_window, mw_gc, 10, 5, "Desktop Actions", th->accent);
    mw_frame_rect(ctx_window, mw_gc, 0, 0, CTX_WIDTH, CTX_HEIGHT, th->accent);

    for (index = 0; index < CTX_ITEM_COUNT; index++) {
        if (index == 5 || index == 8 || index == 10)
            mw_fill_rect(ctx_window, mw_gc, 8, y, CTX_WIDTH - 16, 1, th->card_border);
        mw_draw_icon_glyph(ctx_window, mw_gc, 10, y + 4, 16, ctx_icons[index]);
        mw_draw_text(ctx_window, mw_gc, 34, y + 4, ctx_labels[index], th->menu_text);
        y += CTX_ITEM_H;
    }
    GrFlush();
}

static void ctx_show(int req_x, int req_y, bool visible)
{
    int x = 0;
    int y = 0;

    if (!visible) {
        if (!ctx_visible)
            return;
        ctx_visible = false;
        GrUnmapWindow(ctx_window);
        return;
    }
    mw_popup_clamp(req_x, req_y, CTX_WIDTH, CTX_HEIGHT, MW_SCREEN_WIDTH, PANEL_Y, &x, &y);
    ctx_visible = true;
    GrMoveWindow(ctx_window, x, y);
    GrMapWindow(ctx_window);
    GrRaiseWindow(ctx_window);
    draw_ctx_menu();
}

static void ctx_execute(int item)
{
    int index;

    switch (item) {
    case 0:
        (void)mw_fs_mkdir("NewFolder");
        mw_app_launch("files");
        break;
    case 1:
        (void)mw_fs_writefile("untitled.txt", "", 0);
        mw_editor_open_path("untitled.txt");
        break;
    case 2:
        mw_app_launch("terminal");
        break;
    case 3:
        for (index = 0; index < desktop_icon_total && index < MW_MAX_APPS; index++)
            icon_selected[index] = true;
        selected_icon = desktop_icon_total > 0 ? 0 : -1;
        draw_desktop();
        break;
    case 4:
        memset(icon_selected, 0, sizeof(icon_selected));
        selected_icon = -1;
        draw_desktop();
        break;
    case 5:
        mw_wallpaper_next();
        custom_wallpaper_path[0] = '\0';
        mw_ui_redraw_all();
        break;
    case 6:
        mw_app_launch("settings");
        break;
    case 7:
        mw_app_launch("sysmon");
        break;
    case 8:
        overview_show(true);
        break;
    case 9:
        draw_desktop();
        draw_panel();
        break;
    case 10:
        for (index = 0; index < mw_app_count(); index++) {
            mw_app *app = mw_app_at(index);
            if (app != NULL && app->open)
                mw_app_close(app);
        }
        break;
    case 11:
        mw_app_launch("about");
        break;
    default:
        break;
    }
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

static int taskbar_app_at(int x, bool *out_prev, bool *out_next)
{
    int ws_x, ov_x, show_x, task_x;
    int task_ids[MW_MAX_APPS];
    int task_total = collect_taskbar_apps(task_ids, MW_MAX_APPS);
    int task_right = MW_SCREEN_WIDTH - 176;
    int avail_w;
    int slot_w = 112;
    int max_slots;
    int scroll = mw_wm()->taskbar_scroll;
    int cursor;
    int index;

    if (out_prev != NULL) *out_prev = false;
    if (out_next != NULL) *out_next = false;
    panel_controls_layout(&ws_x, &ov_x, &show_x, &task_x);
    avail_w = task_right - task_x;
    if (task_total * (slot_w + 4) > avail_w) {
        max_slots = (avail_w - 44) / (slot_w + 4);
        if (max_slots < 1)
            max_slots = 1;
        if (x >= task_x && x < task_x + 18) {
            if (out_prev != NULL) *out_prev = true;
            return -1;
        }
        if (x >= task_right - 20 && x < task_right - 2) {
            if (out_next != NULL) *out_next = true;
            return -1;
        }
        cursor = task_x + 22;
    } else {
        max_slots = task_total;
        scroll = 0;
        cursor = task_x;
    }

    for (index = 0; index < max_slots && scroll + index < task_total; index++) {
        if (x >= cursor && x < cursor + slot_w)
            return task_ids[scroll + index];
        cursor += slot_w + 4;
    }
    return -1;
}

static void draw_winctx_menu(void)
{
    const mw_theme_palette *th = mw_theme_current();
    const mw_wm_window *w = mw_wm_find_const(mw_wm(), winctx_app_idx);
    mw_app *app = mw_app_at(winctx_app_idx);
    const char *labels[WINCTX_COUNT];
    int y = WINCTX_HEADER_H + 4;
    int i;

    labels[0] = (w != NULL && w->minimized) ? "Restore Window" : "Minimize Window";
    labels[1] = (w != NULL && w->maximized) ? "Unmaximize" : "Maximize Window";
    labels[2] = "Snap Left";
    labels[3] = "Snap Right";
    labels[4] = "Snap Top-Left";
    labels[5] = (w != NULL && w->always_on_top) ? "* Always on Top" : "Always on Top";
    labels[6] = (w != NULL && w->sticky) ? "* All Desktops" : "All Desktops";
    labels[7] = "Move Next Desktop";
    labels[8] = "Close Window";

    mw_fill_rect(winctx_window, mw_gc, 0, 0, WINCTX_W, WINCTX_H, th->menu);
    mw_fill_rect(winctx_window, mw_gc, 0, 0, WINCTX_W, WINCTX_HEADER_H, th->panel);
    mw_draw_text_limited(winctx_window, mw_gc, 8, 5,
                         app != NULL ? app->title : "Window", 18, th->accent);
    mw_frame_rect(winctx_window, mw_gc, 0, 0, WINCTX_W, WINCTX_H, th->accent);
    for (i = 0; i < WINCTX_COUNT; i++) {
        mw_draw_text(winctx_window, mw_gc, 10, y + 3, labels[i], th->menu_text);
        y += WINCTX_ITEM_H;
    }
    GrFlush();
}

static void winctx_show(int app_idx, int req_x, int req_y, bool visible)
{
    int x = 0;
    int y = 0;

    if (!visible || app_idx < 0) {
        if (!winctx_visible)
            return;
        winctx_visible = false;
        winctx_app_idx = -1;
        GrUnmapWindow(winctx_window);
        return;
    }
    winctx_app_idx = app_idx;
    mw_popup_clamp(req_x, req_y, WINCTX_W, WINCTX_H, MW_SCREEN_WIDTH, MW_SCREEN_HEIGHT,
                   &x, &y);
    winctx_visible = true;
    GrMoveWindow(winctx_window, x, y);
    GrMapWindow(winctx_window);
    GrRaiseWindow(winctx_window);
    draw_winctx_menu();
}

static void winctx_execute(int item)
{
    mw_app *app = mw_app_at(winctx_app_idx);
    mw_wm_window *w = mw_wm_find(mw_wm(), winctx_app_idx);
    int idx = winctx_app_idx;

    if (app == NULL || w == NULL)
        return;
    switch (item) {
    case 0:
        if (w->minimized)
            mw_app_restore(app);
        else
            mw_app_minimize(app);
        break;
    case 1:
        mw_app_toggle_maximize(app);
        break;
    case 2:
        mw_app_snap(app, MW_SNAP_LEFT);
        break;
    case 3:
        mw_app_snap(app, MW_SNAP_RIGHT);
        break;
    case 4:
        mw_app_snap(app, MW_SNAP_TOP_LEFT);
        break;
    case 5:
        mw_wm_set_always_on_top(mw_wm(), idx, !w->always_on_top);
        mw_app_sync_all_wm();
        break;
    case 6:
        mw_wm_set_sticky(mw_wm(), idx, !w->sticky);
        mw_app_sync_all_wm();
        break;
    case 7:
        mw_wm_move_to_workspace(mw_wm(), idx,
                                (w->workspace + 1) % mw_wm()->workspace_count);
        mw_app_sync_all_wm();
        break;
    case 8:
        mw_app_close(app);
        break;
    default:
        break;
    }
}

static void draw_overview(void)
{
    const mw_theme_palette *th = mw_theme_current();
    const mw_wm_state *wm = mw_wm();
    int card_idx = 0;
    int i;

    mw_fill_rect(overview_window, mw_gc, 0, 0, OV_W, OV_H, th->panel);
    mw_fill_rect(overview_window, mw_gc, 0, 0, OV_W, 32, th->panel_hi);
    mw_draw_text(overview_window, mw_gc, 14, 8,
                 "Window Overview  (Click any open window to focus/switch)", th->accent);
    mw_frame_rect(overview_window, mw_gc, 0, 0, OV_W, OV_H, th->accent);

    for (i = 0; i < mw_app_count() && card_idx < 9; i++) {
        mw_app *app = mw_app_at(i);
        const mw_wm_window *w = mw_wm_find_const(wm, i);
        int col = card_idx % 3;
        int row = card_idx / 3;
        int cx = 18 + col * 204;
        int cy = 48 + row * 104;
        char meta[32];

        if (app == NULL || !app->open || w == NULL)
            continue;
        mw_fill_rect(overview_window, mw_gc, cx, cy, 192, 92, th->card);
        mw_frame_rect(overview_window, mw_gc, cx, cy, 192, 92,
                      wm->active_id == i ? th->accent : th->card_border);
        mw_draw_icon_glyph(overview_window, mw_gc, cx + 10, cy + 12, 24, app->id);
        mw_draw_text_limited(overview_window, mw_gc, cx + 42, cy + 14, app->title, 18,
                             th->panel_text);
        (void)snprintf(meta, sizeof(meta), "WS %d%s", w->workspace + 1,
                       w->minimized ? " [Min]" : (w->maximized ? " [Max]" : ""));
        mw_draw_text_limited(overview_window, mw_gc, cx + 42, cy + 44, meta, 18,
                             th->muted);
        card_idx++;
    }
    if (card_idx == 0) {
        mw_draw_text(overview_window, mw_gc, 20, 64, "No open windows.", th->muted);
    }
    GrFlush();
}

static void overview_show(bool visible)
{
    if (visible == overview_visible)
        return;
    overview_visible = visible;
    if (visible) {
        GrMoveWindow(overview_window, (MW_SCREEN_WIDTH - OV_W) / 2,
                     (MW_SCREEN_HEIGHT - OV_H) / 2);
        GrMapWindow(overview_window);
        GrRaiseWindow(overview_window);
        GrSetFocus(overview_window);
        draw_overview();
    } else {
        GrUnmapWindow(overview_window);
    }
    draw_panel();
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

void mw_desktop_set_wallpaper_path(const char *path)
{
    if (path == NULL)
        custom_wallpaper_path[0] = '\0';
    else
        (void)snprintf(custom_wallpaper_path, sizeof(custom_wallpaper_path), "%s", path);
}

const char *mw_desktop_wallpaper_path(void)
{
    return custom_wallpaper_path;
}

void mw_desktop_redraw_all(void)
{
    if (desktop_window != 0) {
        GrMoveWindow(desktop_window, 0, desktop_area_y());
        draw_desktop();
    }
    if (panel_window != 0) {
        GrMoveWindow(panel_window, 0, desktop_panel_y());
        draw_panel();
    }
    if (menu_window != 0 && menu_visible)
        draw_menu();
    if (ctx_window != 0 && ctx_visible)
        draw_ctx_menu();
    if (winctx_window != 0 && winctx_visible)
        draw_winctx_menu();
    if (overview_window != 0 && overview_visible)
        draw_overview();
}

void mw_desktop_init(void)
{
    const mw_theme_palette *th = mw_theme_current();
    GR_WM_PROPERTIES properties;
    int height = menu_height_px();

    mw_click_reset(&desktop_clicks);
    mw_click_reset(&menu_clicks);
    mw_click_reset(&quick_clicks);
    rebuild_desktop_layout();

    desktop_window = GrNewWindowEx(GR_WM_PROPS_NODECORATE | GR_WM_PROPS_NOFOCUS |
                                   GR_WM_PROPS_NOMOVE | GR_WM_PROPS_NORAISE,
                                   "Desktop", GR_ROOT_WINDOW_ID, 0, desktop_area_y(),
                                   MW_SCREEN_WIDTH, PANEL_Y, th->desktop_top);
    panel_window = GrNewWindowEx(GR_WM_PROPS_NODECORATE | GR_WM_PROPS_NOFOCUS |
                                 GR_WM_PROPS_NOMOVE | GR_WM_PROPS_NORAISE,
                                 "Panel", GR_ROOT_WINDOW_ID, 0, desktop_panel_y(),
                                 MW_SCREEN_WIDTH, MW_PANEL_HEIGHT, th->panel);
    menu_window = GrNewWindowEx(GR_WM_PROPS_NODECORATE | GR_WM_PROPS_NOMOVE |
                                GR_WM_PROPS_NORAISE,
                                "Menu", GR_ROOT_WINDOW_ID, 6, PANEL_Y - height - 4,
                                MENU_WIDTH, height, th->menu);
    ctx_window = GrNewWindowEx(GR_WM_PROPS_NODECORATE | GR_WM_PROPS_NOFOCUS |
                               GR_WM_PROPS_NOMOVE | GR_WM_PROPS_NORAISE,
                               "ContextMenu", GR_ROOT_WINDOW_ID, 0, 0,
                               CTX_WIDTH, CTX_HEIGHT, th->menu);
    winctx_window = GrNewWindowEx(GR_WM_PROPS_NODECORATE | GR_WM_PROPS_NOFOCUS |
                                  GR_WM_PROPS_NOMOVE | GR_WM_PROPS_NORAISE,
                                  "WinCtxMenu", GR_ROOT_WINDOW_ID, 0, 0,
                                  WINCTX_W, WINCTX_H, th->menu);
    overview_window = GrNewWindowEx(GR_WM_PROPS_NODECORATE | GR_WM_PROPS_NOFOCUS |
                                    GR_WM_PROPS_NOMOVE | GR_WM_PROPS_NORAISE,
                                    "Overview", GR_ROOT_WINDOW_ID, 0, 0,
                                    OV_W, OV_H, th->panel);
    tooltip_window = GrNewWindowEx(GR_WM_PROPS_NODECORATE | GR_WM_PROPS_NOFOCUS |
                                   GR_WM_PROPS_NOMOVE | GR_WM_PROPS_NORAISE,
                                   "Tooltip", GR_ROOT_WINDOW_ID, 6, PANEL_Y - 28,
                                   236, 24, th->panel);

    memset(&properties, 0, sizeof(properties));
    properties.flags = GR_WM_FLAGS_PROPS;
    properties.props = GR_WM_PROPS_NODECORATE | GR_WM_PROPS_NOFOCUS | GR_WM_PROPS_NOMOVE |
                       GR_WM_PROPS_NORAISE;
    GrSetWMProperties(desktop_window, &properties);
    GrSetWMProperties(panel_window, &properties);
    GrSetWMProperties(menu_window, &properties);
    GrSetWMProperties(ctx_window, &properties);
    GrSetWMProperties(winctx_window, &properties);
    GrSetWMProperties(overview_window, &properties);
    GrSetWMProperties(tooltip_window, &properties);

    GrSelectEvents(desktop_window, GR_EVENT_MASK_EXPOSURE | GR_EVENT_MASK_BUTTON_DOWN |
                                   GR_EVENT_MASK_BUTTON_UP | GR_EVENT_MASK_MOUSE_MOTION |
                                   GR_EVENT_MASK_KEY_DOWN);
    GrSelectEvents(panel_window, GR_EVENT_MASK_EXPOSURE | GR_EVENT_MASK_BUTTON_DOWN |
                                 GR_EVENT_MASK_BUTTON_UP | GR_EVENT_MASK_MOUSE_MOTION |
                                 GR_EVENT_MASK_MOUSE_EXIT);
    GrSelectEvents(menu_window, GR_EVENT_MASK_EXPOSURE | GR_EVENT_MASK_BUTTON_DOWN |
                                GR_EVENT_MASK_BUTTON_UP | GR_EVENT_MASK_MOUSE_MOTION |
                                GR_EVENT_MASK_KEY_DOWN);
    GrSelectEvents(ctx_window, GR_EVENT_MASK_EXPOSURE | GR_EVENT_MASK_BUTTON_DOWN |
                               GR_EVENT_MASK_BUTTON_UP | GR_EVENT_MASK_MOUSE_MOTION);
    GrSelectEvents(winctx_window, GR_EVENT_MASK_EXPOSURE | GR_EVENT_MASK_BUTTON_DOWN |
                                  GR_EVENT_MASK_BUTTON_UP | GR_EVENT_MASK_MOUSE_MOTION);
    GrSelectEvents(overview_window, GR_EVENT_MASK_EXPOSURE | GR_EVENT_MASK_BUTTON_DOWN |
                                    GR_EVENT_MASK_KEY_DOWN);

    GrMapWindow(desktop_window);
    GrMapWindow(panel_window);
    GrMapWindow(menu_window);
    GrUnmapWindow(menu_window);
    GrMapWindow(ctx_window);
    GrUnmapWindow(ctx_window);
    GrMapWindow(winctx_window);
    GrUnmapWindow(winctx_window);
    GrMapWindow(overview_window);
    GrUnmapWindow(overview_window);
    GrMapWindow(tooltip_window);
    GrUnmapWindow(tooltip_window);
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

bool mw_desktop_handle_global_key(GR_EVENT *event)
{
    GR_KEY k;
    GR_KEYMOD mods;

    if (event == NULL || event->type != GR_EVENT_TYPE_KEY_DOWN)
        return false;
    k = event->keystroke.ch;
    mods = event->keystroke.modifiers;
    if (k == MWKEY_TAB && ((mods & (MWKMOD_LALT | MWKMOD_LCTRL)) != 0)) {
        mw_wm_cycle_focus(mw_wm(), (mods & MWKMOD_LSHIFT) != 0);
        mw_app_sync_all_wm();
        draw_panel();
        return true;
    }
    return false;
}

void mw_desktop_event(GR_EVENT *event)
{
    GR_WINDOW_ID wid;
    uint32_t now_ms = mw_v7host_ticks_ms();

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
        else if (wid == ctx_window)
            draw_ctx_menu();
        else if (wid == winctx_window)
            draw_winctx_menu();
        else if (wid == overview_window)
            draw_overview();
        break;
    case GR_EVENT_TYPE_MOUSE_MOTION:
        if (drag_selecting && event->mouse.wid == desktop_window) {
            int rx = drag_x0 < event->mouse.x ? drag_x0 : event->mouse.x;
            int ry = drag_y0 < event->mouse.y ? drag_y0 : event->mouse.y;
            int rw = drag_x0 < event->mouse.x ? (event->mouse.x - drag_x0)
                                             : (drag_x0 - event->mouse.x);
            int rh = drag_y0 < event->mouse.y ? (event->mouse.y - drag_y0)
                                             : (drag_y0 - event->mouse.y);
            int idx;
            drag_x1 = event->mouse.x;
            drag_y1 = event->mouse.y;
            selected_icon = -1;
            for (idx = 0; idx < desktop_icon_total && idx < MW_MAX_APPS; idx++) {
                icon_selected[idx] = mw_rects_intersect(
                    rx, ry, rw, rh, desktop_icons[idx].x, desktop_icons[idx].y,
                    ICON_WIDTH, ICON_HEIGHT);
                if (icon_selected[idx] && selected_icon < 0)
                    selected_icon = idx;
            }
            draw_desktop();
        } else if (event->mouse.wid == panel_window) {
            tooltip_show(!menu_visible && event->mouse.x >= 6 &&
                         event->mouse.x < 6 + MENU_BUTTON_WIDTH);
        } else {
            tooltip_show(false);
        }
        break;
    case GR_EVENT_TYPE_BUTTON_UP:
        if (drag_selecting) {
            drag_selecting = false;
            draw_desktop();
        }
        break;
    case GR_EVENT_TYPE_MOUSE_EXIT:
        if (event->general.wid == panel_window)
            tooltip_show(false);
        break;
    case GR_EVENT_TYPE_BUTTON_DOWN:
        wid = event->button.wid;
        tooltip_show(false);
        if (wid == desktop_window) {
            menu_show(false);
            if ((event->button.buttons & GR_BUTTON_R) != 0) {
                ctx_show(event->button.x, event->button.y, true);
            } else {
                int icon = desktop_icon_at(event->button.x, event->button.y);
                ctx_show(0, 0, false);
                GrSetFocus(desktop_window);
                if (icon >= 0) {
                    bool was_selected = (selected_icon == icon);
                    bool same_second_dbl = (was_selected && desktop_clicks.has_last &&
                                            desktop_clicks.last_id == icon &&
                                            now_ms >= desktop_clicks.last_time_ms &&
                                            (now_ms - desktop_clicks.last_time_ms) <= 1100U);
                    int i;
                    if ((event->button.modifiers & MWKMOD_LCTRL) != 0) {
                        icon_selected[icon] = !icon_selected[icon];
                    } else {
                        for (i = 0; i < MW_MAX_APPS; i++)
                            icon_selected[i] = false;
                        icon_selected[icon] = true;
                    }
                    selected_icon = icon;
                    draw_desktop();
                    if (mw_click_is_double(&desktop_clicks, icon, event->button.x,
                                           event->button.y, now_ms) ||
                        same_second_dbl) {
                        mw_click_reset(&desktop_clicks);
                        mw_app_launch(desktop_icons[icon].app_id);
                    }
                } else {
                    int i;
                    mw_click_reset(&desktop_clicks);
                    for (i = 0; i < MW_MAX_APPS; i++)
                        icon_selected[i] = false;
                    selected_icon = -1;
                    drag_selecting = true;
                    drag_x0 = event->button.x;
                    drag_y0 = event->button.y;
                    drag_x1 = event->button.x;
                    drag_y1 = event->button.y;
                    draw_desktop();
                }
            }
        } else if (wid == ctx_window) {
            int y = event->button.y;
            int item = (y - CTX_HEADER_H - CTX_PADDING) / CTX_ITEM_H;
            ctx_show(0, 0, false);
            if (y >= CTX_HEADER_H + CTX_PADDING && item >= 0 && item < CTX_ITEM_COUNT)
                ctx_execute(item);
        } else if (wid == winctx_window) {
            int y = event->button.y;
            int item = (y - WINCTX_HEADER_H - 4) / WINCTX_ITEM_H;
            if (y >= WINCTX_HEADER_H + 4 && item >= 0 && item < WINCTX_COUNT)
                winctx_execute(item);
            winctx_show(-1, 0, 0, false);
        } else if (wid == overview_window) {
            int x = event->button.x;
            int y = event->button.y;
            int card_idx = 0;
            int i;
            for (i = 0; i < mw_app_count() && card_idx < 9; i++) {
                mw_app *app = mw_app_at(i);
                int col = card_idx % 3;
                int row = card_idx / 3;
                int cx = 18 + col * 204;
                int cy = 48 + row * 104;
                if (app == NULL || !app->open)
                    continue;
                if (x >= cx && x < cx + 192 && y >= cy && y < cy + 92) {
                    overview_show(false);
                    mw_app_restore(app);
                    return;
                }
                card_idx++;
            }
            overview_show(false);
        } else if (wid == panel_window) {
            int x = event->button.x;
            int ws_x, ov_x, show_x, task_x;
            ctx_show(0, 0, false);
            winctx_show(-1, 0, 0, false);
            panel_controls_layout(&ws_x, &ov_x, &show_x, &task_x);
            if (x < 6 + MENU_BUTTON_WIDTH + 4) {
                menu_show(!menu_visible);
            } else if (x >= ws_x && x < ws_x + mw_wm()->workspace_count * 24) {
                int ws = (x - ws_x) / 24;
                menu_show(false);
                mw_wm_switch_workspace(mw_wm(), ws);
                mw_app_sync_all_wm();
            } else if (x >= ov_x && x < ov_x + 28) {
                menu_show(false);
                overview_show(!overview_visible);
            } else if (x >= show_x && x < show_x + 24) {
                menu_show(false);
                mw_wm_toggle_show_desktop(mw_wm());
                mw_app_sync_all_wm();
            } else if (x >= MW_SCREEN_WIDTH - 170 && x < MW_SCREEN_WIDTH - 140) {
                menu_show(false);
                mw_app_launch("settings");
            } else if (x >= MW_SCREEN_WIDTH - 136 && x < MW_SCREEN_WIDTH - 6) {
                menu_show(false);
                mw_app_launch("calendar");
            } else {
                int quick = quick_launch_at(x);
                if (quick >= 0) {
                    menu_show(false);
                    selected_quick_item = quick;
                    draw_panel();
                    mw_app_launch(quick_ids[quick]);
                } else {
                    bool hit_prev = false;
                    bool hit_next = false;
                    int index = taskbar_app_at(x, &hit_prev, &hit_next);
                    menu_show(false);
                    if (hit_prev || hit_next) {
                        int tmp_ids[MW_MAX_APPS];
                        int tot = collect_taskbar_apps(tmp_ids, MW_MAX_APPS);
                        mw_wm_taskbar_scroll(mw_wm(), hit_prev ? -1 : 1, tot, 3);
                        draw_panel();
                    } else if (index >= 0) {
                        mw_app *app = mw_app_at(index);
                        if ((event->button.buttons & GR_BUTTON_R) != 0) {
                            winctx_show(index, event->button.x, desktop_panel_y() - WINCTX_H - 4,
                                        true);
                        } else {
                            const mw_wm_window *w = mw_wm_find_const(mw_wm(), index);
                            if (mw_wm()->active_id == index && w != NULL && !w->minimized)
                                mw_app_minimize(app);
                            else
                                mw_app_restore(app);
                        }
                    }
                }
            }
        } else if (wid == menu_window) {
            int mx = event->button.x;
            int my = event->button.y;
            ctx_show(0, 0, false);
            if ((event->button.changebuttons & GR_BUTTON_SCROLLUP) != 0) {
                if (menu_scroll > 0)
                    menu_scroll -= 3;
                if (menu_scroll < 0)
                    menu_scroll = 0;
                draw_menu();
                break;
            } else if ((event->button.changebuttons & GR_BUTTON_SCROLLDN) != 0) {
                menu_scroll += 3;
                draw_menu();
                break;
            }
            if (my >= MENU_H - MENU_FOOTER_H) {
                if (mx >= 10 && mx < 116) {
                    menu_show(false);
                    mw_app_launch("settings");
                } else if (mx >= 124 && mx < 230) {
                    menu_show(false);
                    mw_app_launch("sysmon");
                } else if (mx >= 238 && mx < 358) {
                    menu_show(false);
                    mw_wm_toggle_show_desktop(mw_wm());
                    mw_app_sync_all_wm();
                }
            } else if (mx < MENU_SIDEBAR_W && my >= MENU_HEADER_HEIGHT) {
                int cat = (my - MENU_HEADER_HEIGHT - 10) / 34;
                if (cat >= 0 && cat < MW_CAT_COUNT) {
                    menu_category = cat;
                    menu_scroll = 0;
                    selected_menu_item = 0;
                    draw_menu();
                }
            } else {
                int item_idx = -1;
                const mw_catalog_entry *entry = menu_entry_at(mx, my, &item_idx);
                if (entry != NULL) {
                    selected_menu_item = item_idx;
                    menu_launch_entry(entry);
                }
            }
        } else {
            menu_show(false);
            ctx_show(0, 0, false);
            winctx_show(-1, 0, 0, false);
            overview_show(false);
        }
        break;
    case GR_EVENT_TYPE_KEY_DOWN:
        if (event->keystroke.ch == MWKEY_ESCAPE) {
            menu_show(false);
            ctx_show(0, 0, false);
            winctx_show(-1, 0, 0, false);
            overview_show(false);
        } else if (menu_visible) {
            const mw_catalog_entry *items[64];
            int total = mw_catalog_query(menu_category, menu_search, items, 64);
            GR_KEY mk = event->keystroke.ch;

            if (total > 64)
                total = 64;
            if (mk == MWKEY_DOWN && total > 0) {
                selected_menu_item = (selected_menu_item + 1) % total;
                if (selected_menu_item < menu_scroll)
                    menu_scroll = selected_menu_item;
                else if (selected_menu_item >= menu_scroll + MENU_VISIBLE_ROWS)
                    menu_scroll = selected_menu_item - MENU_VISIBLE_ROWS + 1;
                draw_menu();
            } else if (mk == MWKEY_UP && total > 0) {
                selected_menu_item = selected_menu_item <= 0 ? total - 1
                                                             : selected_menu_item - 1;
                if (selected_menu_item < menu_scroll)
                    menu_scroll = selected_menu_item;
                else if (selected_menu_item >= menu_scroll + MENU_VISIBLE_ROWS)
                    menu_scroll = selected_menu_item - MENU_VISIBLE_ROWS + 1;
                draw_menu();
            } else if (mk == MWKEY_PAGEUP) {
                menu_scroll -= MENU_VISIBLE_ROWS;
                if (menu_scroll < 0)
                    menu_scroll = 0;
                draw_menu();
            } else if (mk == MWKEY_PAGEDOWN) {
                menu_scroll += MENU_VISIBLE_ROWS;
                draw_menu();
            } else if (mk == MWKEY_ENTER && selected_menu_item >= 0 &&
                       selected_menu_item < total) {
                menu_launch_entry(items[selected_menu_item]);
            } else if (mk == MWKEY_BACKSPACE) {
                size_t sl = strlen(menu_search);
                if (sl > 0U) {
                    menu_search[sl - 1U] = '\0';
                    menu_scroll = 0;
                    selected_menu_item = 0;
                    draw_menu();
                }
            } else if (mk >= 32 && mk < 127) {
                size_t sl = strlen(menu_search);
                if (sl + 1U < sizeof(menu_search)) {
                    menu_search[sl] = (char)mk;
                    menu_search[sl + 1U] = '\0';
                    menu_scroll = 0;
                    selected_menu_item = 0;
                    draw_menu();
                }
            }
        } else if (event->keystroke.wid == desktop_window && desktop_icon_total > 0) {
            GR_KEY k = event->keystroke.ch;
            int prev = selected_icon;
            if (k == MWKEY_DOWN || k == MWKEY_RIGHT) {
                selected_icon = (selected_icon + 1) % desktop_icon_total;
            } else if (k == MWKEY_UP || k == MWKEY_LEFT) {
                selected_icon = selected_icon <= 0 ? desktop_icon_total - 1
                                                   : selected_icon - 1;
            } else if (k == MWKEY_ENTER && selected_icon >= 0) {
                mw_app_launch(desktop_icons[selected_icon].app_id);
                break;
            }
            if (prev != selected_icon) {
                if (prev >= 0 && prev < desktop_icon_total)
                    draw_desktop_icon(prev);
                draw_desktop_icon(selected_icon);
                GrFlush();
            }
        }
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
