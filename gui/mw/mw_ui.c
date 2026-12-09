/* ReUnix project code; not part of original Research Unix V7.
 *
 * Shared desktop UI helpers: graphics context, text metrics, drawing,
 * KDE Breeze-style controls, vector icons, and the fixed app registry.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <v7_sys.h>

#include "mw/mw_theme.h"
#include "mw/mw_ui.h"

GR_GC_ID mw_gc;
GR_FONT_ID mw_font;
int mw_char_width = 8;
int mw_char_height = 16;

static int log_fd = -1;
static mw_app *app_table[MW_MAX_APPS];
static int app_total;
static mw_wm_state global_wm;

void mw_debug_log(const char *text)
{
    if (log_fd < 0)
        log_fd = v7_creat("/tmp/mw.log", 0644);
    if (log_fd >= 0 && text != NULL)
        (void)v7_write(log_fd, text, strlen(text));
}

int32_t mw_local_time(int32_t *out)
{
    static int offset_minutes;
    static bool offset_loaded;
    int32_t value;

    if (!offset_loaded) {
        char buffer[16];
        int descriptor = v7_open("/etc/reunix_tz", V7_O_RDONLY);

        offset_loaded = true;
        if (descriptor >= 0) {
            int count = v7_read(descriptor, buffer, sizeof(buffer) - 1);

            (void)v7_close(descriptor);
            if (count > 0) {
                buffer[count] = '\0';
                offset_minutes = atoi(buffer);
            }
        }
    }
    value = v7_time(NULL) + offset_minutes * 60;
    if (out != NULL)
        *out = value;
    return value;
}

void mw_ui_init(void)
{
    GR_FONT_INFO info;

    mw_gc = GrNewGC();
    mw_wm_init(&global_wm, MW_SCREEN_WIDTH, MW_SCREEN_HEIGHT, MW_PANEL_HEIGHT);
    /* Text sits on surfaces painted by the caller; never fill behind glyphs. */
    GrSetGCUseBackground(mw_gc, GR_FALSE);
    mw_font = GrCreateFontEx(GR_FONT_SYSTEM_FIXED, 0, 0, NULL);
    if (mw_font != 0) {
        GrSetGCFont(mw_gc, mw_font);
        memset(&info, 0, sizeof(info));
        GrGetFontInfo(mw_font, &info);
        if (info.maxwidth > 0)
            mw_char_width = info.maxwidth;
        if (info.height > 0)
            mw_char_height = info.height;
    }
}

int mw_text_width(const char *text)
{
    if (text == NULL)
        return 0;
    return (int)strlen(text) * mw_char_width;
}

void mw_fill_rect(GR_WINDOW_ID wid, GR_GC_ID gc, int x, int y, int width, int height,
                  GR_COLOR color)
{
    if (width <= 0 || height <= 0)
        return;
    GrSetGCForeground(gc, color);
    GrFillRect(wid, gc, x, y, width, height);
}

void mw_frame_rect(GR_WINDOW_ID wid, GR_GC_ID gc, int x, int y, int width, int height,
                   GR_COLOR color)
{
    if (width <= 0 || height <= 0)
        return;
    GrSetGCForeground(gc, color);
    GrRect(wid, gc, x, y, width - 1, height - 1);
}

void mw_draw_text(GR_WINDOW_ID wid, GR_GC_ID gc, int x, int y, const char *text,
                  GR_COLOR color)
{
    if (text == NULL || *text == '\0')
        return;
    GrSetGCForeground(gc, color);
    GrText(wid, gc, x, y, (void *)text, (int)strlen(text), GR_TFTOP);
}

void mw_draw_text_limited(GR_WINDOW_ID wid, GR_GC_ID gc, int x, int y, const char *text,
                         int max_chars, GR_COLOR color)
{
    int length;

    if (text == NULL || max_chars <= 0)
        return;
    length = (int)strlen(text);
    if (length > max_chars)
        length = max_chars;
    if (length <= 0)
        return;
    GrSetGCForeground(gc, color);
    GrText(wid, gc, x, y, (void *)text, length, GR_TFTOP);
}

void mw_draw_text_right(GR_WINDOW_ID wid, GR_GC_ID gc, int right_x, int y, const char *text,
                        GR_COLOR color)
{
    mw_draw_text(wid, gc, right_x - mw_text_width(text), y, text, color);
}

void mw_draw_gradient_v(GR_WINDOW_ID wid, GR_GC_ID gc, int x, int y, int width, int height,
                        GR_COLOR top, GR_COLOR bottom, int bands)
{
    int tr = top & 0xff;
    int tg = (top >> 8) & 0xff;
    int tb = (top >> 16) & 0xff;
    int br = bottom & 0xff;
    int bg = (bottom >> 8) & 0xff;
    int bb = (bottom >> 16) & 0xff;
    int band;

    if (width <= 0 || height <= 0)
        return;
    if (bands <= 1) {
        mw_fill_rect(wid, gc, x, y, width, height, top);
        return;
    }
    for (band = 0; band < bands; band++) {
        int y0 = y + (band * height) / bands;
        int y1 = y + ((band + 1) * height) / bands;
        GR_COLOR color = GR_RGB((tr * (bands - 1 - band) + br * band) / (bands - 1),
                                (tg * (bands - 1 - band) + bg * band) / (bands - 1),
                                (tb * (bands - 1 - band) + bb * band) / (bands - 1));
        mw_fill_rect(wid, gc, x, y0, width, y1 - y0, color);
    }
}

void mw_draw_button(GR_WINDOW_ID wid, GR_GC_ID gc, int x, int y, int width, int height,
                    const char *label, bool active, bool accent)
{
    const mw_theme_palette *th = mw_theme_current();
    GR_COLOR fill = accent ? th->select
                           : (active ? th->button_hi : th->button);
    GR_COLOR border = (accent || active) ? th->accent : th->card_border;
    GR_COLOR fg = accent ? GR_RGB(255, 255, 255) : th->panel_text;
    int text_x;
    int text_y;

    mw_fill_rect(wid, gc, x, y, width, height, fill);
    if (!accent && height > 4)
        mw_fill_rect(wid, gc, x + 1, y + 1, width - 2, 1, th->panel_hi);
    mw_frame_rect(wid, gc, x, y, width, height, border);
    if (active && !accent && height > 6)
        mw_fill_rect(wid, gc, x + 2, y + height - 2, width - 4, 2, th->accent);
    if (label != NULL && *label != '\0') {
        text_x = x + (width - mw_text_width(label)) / 2;
        if (text_x < x + 4)
            text_x = x + 4;
        text_y = y + (height - mw_char_height) / 2;
        mw_draw_text_limited(wid, gc, text_x, text_y, label, (width - 8) / mw_char_width,
                             fg);
    }
}

void mw_draw_reunix_logo(GR_WINDOW_ID wid, GR_GC_ID gc, int x, int y, int size)
{
    const mw_theme_palette *th = mw_theme_current();

    mw_fill_rect(wid, gc, x, y, size, size, GR_RGB(24, 52, 92));
    mw_frame_rect(wid, gc, x, y, size, size, th->accent);
    /* Stylized 'R' + Unix bars inside emblem. */
    mw_fill_rect(wid, gc, x + 4, y + 4, 3, size - 8, GR_RGB(240, 248, 255));
    mw_fill_rect(wid, gc, x + 4, y + 4, size - 9, 3, th->accent);
    mw_fill_rect(wid, gc, x + size - 7, y + 6, 3, size / 2 - 5, th->accent);
    mw_fill_rect(wid, gc, x + 6, y + size / 2 - 1, size - 11, 2, GR_RGB(240, 248, 255));
    mw_fill_rect(wid, gc, x + size / 2, y + size / 2 + 1, 3, size / 2 - 5,
                 GR_RGB(240, 248, 255));
    mw_fill_rect(wid, gc, x + size - 7, y + size - 7, 3, 3, th->accent2);
}

void mw_draw_icon_glyph(GR_WINDOW_ID wid, GR_GC_ID gc, int x, int y, int size,
                        const char *id)
{
    GR_COLOR badge = MW_COLOR_ICON;
    GR_COLOR border = MW_COLOR_ACCENT;
    int pad = size / 6;

    if (id == NULL)
        id = "";
    if (strcmp(id, "terminal") == 0) {
        badge = GR_RGB(24, 34, 46);
        border = GR_RGB(72, 206, 146);
        mw_fill_rect(wid, gc, x, y, size, size, badge);
        mw_frame_rect(wid, gc, x, y, size, size, border);
        mw_fill_rect(wid, gc, x + 2, y + 2, size - 4, 4, GR_RGB(48, 64, 84));
        mw_draw_text(wid, gc, x + pad, y + size / 3, ">_", border);
    } else if (strcmp(id, "files") == 0) {
        badge = GR_RGB(42, 118, 198);
        border = GR_RGB(122, 198, 250);
        mw_fill_rect(wid, gc, x + 2, y + 2, size / 2 - 2, 5, border);
        mw_fill_rect(wid, gc, x, y + 5, size, size - 6, badge);
        mw_frame_rect(wid, gc, x, y + 5, size, size - 6, border);
        mw_fill_rect(wid, gc, x + 3, y + 9, size - 6, 3, GR_RGB(190, 226, 255));
    } else if (strcmp(id, "editor") == 0) {
        badge = GR_RGB(224, 232, 244);
        border = GR_RGB(76, 146, 224);
        mw_fill_rect(wid, gc, x + 2, y, size - 4, size, badge);
        mw_frame_rect(wid, gc, x + 2, y, size - 4, size, border);
        mw_fill_rect(wid, gc, x + 6, y + 6, size - 12, 2, GR_RGB(60, 110, 180));
        mw_fill_rect(wid, gc, x + 6, y + 11, size - 14, 2, GR_RGB(100, 120, 150));
        mw_fill_rect(wid, gc, x + 6, y + 16, size - 12, 2, GR_RGB(100, 120, 150));
    } else if (strcmp(id, "archive") == 0) {
        badge = GR_RGB(168, 112, 46);
        border = GR_RGB(240, 188, 98);
        mw_fill_rect(wid, gc, x, y + 2, size, size - 2, badge);
        mw_frame_rect(wid, gc, x, y + 2, size, size - 2, border);
        mw_fill_rect(wid, gc, x + size / 2 - 2, y + 3, 4, size - 5, border);
        mw_fill_rect(wid, gc, x + 4, y + size / 2 - 1, size - 8, 3, GR_RGB(252, 224, 160));
    } else if (strcmp(id, "calendar") == 0) {
        badge = GR_RGB(232, 238, 246);
        border = GR_RGB(214, 76, 76);
        mw_fill_rect(wid, gc, x, y + 2, size, size - 2, badge);
        mw_fill_rect(wid, gc, x, y + 2, size, 7, border);
        mw_frame_rect(wid, gc, x, y + 2, size, size - 2, GR_RGB(120, 136, 160));
        mw_draw_text(wid, gc, x + size / 4, y + 10, "31", GR_RGB(30, 38, 52));
    } else if (strcmp(id, "calc") == 0) {
        badge = GR_RGB(48, 58, 74);
        border = GR_RGB(92, 188, 236);
        mw_fill_rect(wid, gc, x + 2, y, size - 4, size, badge);
        mw_frame_rect(wid, gc, x + 2, y, size - 4, size, border);
        mw_fill_rect(wid, gc, x + 5, y + 4, size - 10, 6, GR_RGB(140, 226, 178));
        mw_fill_rect(wid, gc, x + 5, y + 13, 5, 4, GR_RGB(190, 206, 224));
        mw_fill_rect(wid, gc, x + 12, y + 13, 5, 4, GR_RGB(190, 206, 224));
    } else if (strcmp(id, "sysmon") == 0) {
        badge = GR_RGB(22, 34, 48);
        border = GR_RGB(61, 174, 233);
        mw_fill_rect(wid, gc, x, y + 2, size, size - 4, badge);
        mw_frame_rect(wid, gc, x, y + 2, size, size - 4, border);
        mw_fill_rect(wid, gc, x + 4, y + size - 10, 4, 6, GR_RGB(46, 198, 126));
        mw_fill_rect(wid, gc, x + 10, y + size - 15, 4, 11, border);
        mw_fill_rect(wid, gc, x + 16, y + size - 12, 4, 8, GR_RGB(238, 180, 64));
    } else if (strcmp(id, "settings") == 0) {
        badge = GR_RGB(48, 60, 78);
        border = GR_RGB(61, 174, 233);
        mw_fill_rect(wid, gc, x, y, size, size, badge);
        mw_frame_rect(wid, gc, x, y, size, size, border);
        mw_fill_rect(wid, gc, x + 4, y + size / 4, size - 8, 2, border);
        mw_fill_rect(wid, gc, x + size / 2, y + size / 4 - 2, 4, 6, GR_RGB(240, 246, 255));
        mw_fill_rect(wid, gc, x + 4, y + (size * 2) / 3, size - 8, 2, border);
        mw_fill_rect(wid, gc, x + 6, y + (size * 2) / 3 - 2, 4, 6, GR_RGB(240, 246, 255));
    } else if (strcmp(id, "clock") == 0) {
        badge = GR_RGB(34, 44, 62);
        border = GR_RGB(130, 198, 246);
        mw_fill_rect(wid, gc, x, y, size, size, badge);
        mw_frame_rect(wid, gc, x, y, size, size, border);
        mw_fill_rect(wid, gc, x + size / 2 - 1, y + 5, 2, size / 2 - 4,
                     GR_RGB(240, 246, 255));
        mw_fill_rect(wid, gc, x + size / 2 - 1, y + size / 2 - 1, size / 3, 2, border);
    } else if (strcmp(id, "viewer") == 0) {
        mw_fill_rect(wid, gc, x, y, size, size, GR_RGB(30, 56, 78));
        mw_frame_rect(wid, gc, x, y, size, size, GR_RGB(98, 198, 244));
        mw_fill_rect(wid, gc, x + 4, y + size / 2, size - 8, size / 3, GR_RGB(62, 168, 120));
        mw_fill_rect(wid, gc, x + size - 10, y + 5, 5, 5, GR_RGB(244, 212, 82));
    } else if (strcmp(id, "paint") == 0) {
        mw_fill_rect(wid, gc, x, y, size, size, GR_RGB(48, 36, 62));
        mw_frame_rect(wid, gc, x, y, size, size, GR_RGB(189, 147, 249));
        mw_fill_rect(wid, gc, x + 4, y + 5, 6, 6, GR_RGB(240, 82, 82));
        mw_fill_rect(wid, gc, x + size / 2, y + 5, 6, 6, GR_RGB(80, 220, 130));
        mw_fill_rect(wid, gc, x + 6, y + size / 2 + 2, size - 12, 4, GR_RGB(90, 180, 245));
    } else if (strcmp(id, "screenshot") == 0) {
        mw_fill_rect(wid, gc, x, y + 3, size, size - 6, GR_RGB(36, 46, 60));
        mw_frame_rect(wid, gc, x, y + 3, size, size - 6, GR_RGB(110, 200, 245));
        mw_fill_rect(wid, gc, x + size / 3, y + size / 3, size / 3, size / 3,
                     GR_RGB(110, 200, 245));
    } else if (strcmp(id, "sysinfo") == 0) {
        mw_fill_rect(wid, gc, x, y, size, size, GR_RGB(28, 52, 84));
        mw_frame_rect(wid, gc, x, y, size, size, GR_RGB(61, 174, 233));
        mw_draw_text(wid, gc, x + pad, y + size / 4, "CPU", GR_RGB(220, 244, 255));
    } else if (strcmp(id, "diskusage") == 0) {
        mw_fill_rect(wid, gc, x, y, size, size, GR_RGB(34, 56, 78));
        mw_frame_rect(wid, gc, x, y, size, size, GR_RGB(98, 198, 244));
        mw_fill_rect(wid, gc, x + 4, y + size - 10, (size - 8) * 2 / 3, 5, GR_RGB(61, 174, 233));
    } else if (strcmp(id, "docview") == 0) {
        mw_fill_rect(wid, gc, x + 2, y, size - 4, size, GR_RGB(232, 238, 246));
        mw_frame_rect(wid, gc, x + 2, y, size - 4, size, GR_RGB(90, 140, 210));
        mw_fill_rect(wid, gc, x + 5, y + 6, size - 10, 2, GR_RGB(70, 90, 120));
        mw_fill_rect(wid, gc, x + 5, y + 11, size - 12, 2, GR_RGB(110, 130, 160));
    } else if (strcmp(id, "taskmgr") == 0) {
        mw_fill_rect(wid, gc, x, y, size, size, GR_RGB(32, 48, 58));
        mw_frame_rect(wid, gc, x, y, size, size, GR_RGB(72, 200, 140));
        mw_draw_text(wid, gc, x + pad, y + size / 4, "PS", GR_RGB(180, 250, 200));
    } else {
        mw_fill_rect(wid, gc, x, y, size, size, badge);
        mw_frame_rect(wid, gc, x, y, size, size, border);
        mw_draw_text(wid, gc, x + size / 3, y + size / 4, "i", GR_RGB(244, 248, 255));
    }
}

void mw_app_register(mw_app *app)
{
    if (app == NULL || app_total >= MW_MAX_APPS)
        return;
    app_table[app_total++] = app;
}

int mw_app_count(void)
{
    return app_total;
}

mw_app *mw_app_at(int index)
{
    if (index < 0 || index >= app_total)
        return NULL;
    return app_table[index];
}

mw_app *mw_app_find(const char *id)
{
    int index;

    if (id == NULL)
        return NULL;
    for (index = 0; index < app_total; index++) {
        if (strcmp(app_table[index]->id, id) == 0)
            return app_table[index];
    }
    return NULL;
}

mw_app *mw_app_from_window(GR_WINDOW_ID wid)
{
    int index;

    for (index = 0; index < app_total; index++) {
        if (app_table[index]->open && app_table[index]->wid == wid)
            return app_table[index];
    }
    return NULL;
}

int mw_app_index_of(const mw_app *app)
{
    int index;

    for (index = 0; index < app_total; index++) {
        if (app_table[index] == app)
            return index;
    }
    return -1;
}

mw_wm_state *mw_wm(void)
{
    return &global_wm;
}

static void apply_wm_window(mw_app *app, int idx)
{
    const mw_wm_window *w = mw_wm_find_const(&global_wm, idx);

    if (app == NULL || !app->open || app->wid == 0 || w == NULL)
        return;
    if (!mw_wm_is_visible(&global_wm, idx)) {
        GrUnmapWindow(app->wid);
        return;
    }
    GrMapWindow(app->wid);
    if (app->x != w->x || app->y != w->y) {
        GrMoveWindow(app->wid, w->x, w->y);
        app->x = w->x;
        app->y = w->y;
    }
    if (app->width != w->w || app->height != w->h) {
        GrResizeWindow(app->wid, w->w, w->h);
        app->width = w->w;
        app->height = w->h;
    }
}

void mw_app_sync_all_wm(void)
{
    int i;

    for (i = 0; i < app_total; i++) {
        apply_wm_window(app_table[i], i);
    }
    for (i = 0; i < app_total; i++) {
        const mw_wm_window *w = mw_wm_find_const(&global_wm, i);
        if (w != NULL && w->always_on_top && mw_wm_is_visible(&global_wm, i) &&
            app_table[i]->open && app_table[i]->wid != 0) {
            GrRaiseWindow(app_table[i]->wid);
        }
    }
    if (global_wm.active_id >= 0 && global_wm.active_id < app_total) {
        mw_app *active = app_table[global_wm.active_id];
        if (active != NULL && active->open && active->wid != 0 &&
            mw_wm_is_visible(&global_wm, global_wm.active_id)) {
            GrRaiseWindow(active->wid);
            GrSetFocus(active->wid);
        }
    }
    mw_desktop_panel_changed();
}

bool mw_app_window(mw_app *app, GR_WM_PROPS props, int width, int height, GR_COLOR background)
{
    GR_WM_PROPERTIES properties;

    if (app == NULL)
        return false;
    app->width = width;
    app->height = height;
    app->wid = GrNewWindowEx(props, app->title, GR_ROOT_WINDOW_ID, app->x, app->y, width,
                             height, background);
    if (app->wid == 0)
        return false;

    memset(&properties, 0, sizeof(properties));
    properties.flags = GR_WM_FLAGS_PROPS | GR_WM_FLAGS_TITLE;
    properties.props = props;
    properties.title = (char *)app->title;
    GrSetWMProperties(app->wid, &properties);

    GrSelectEvents(app->wid, GR_EVENT_MASK_EXPOSURE | GR_EVENT_MASK_BUTTON_DOWN |
                                GR_EVENT_MASK_BUTTON_UP | GR_EVENT_MASK_MOUSE_MOTION |
                                GR_EVENT_MASK_KEY_DOWN | GR_EVENT_MASK_KEY_UP |
                                GR_EVENT_MASK_CLOSE_REQ | GR_EVENT_MASK_FOCUS_IN |
                                GR_EVENT_MASK_FOCUS_OUT | GR_EVENT_MASK_MOUSE_ENTER |
                                GR_EVENT_MASK_MOUSE_EXIT);
    GrMapWindow(app->wid);
    app->open = true;
    mw_wm_open_window(&global_wm, mw_app_index_of(app), app->x, app->y, width, height);
    return true;
}

void mw_app_launch(const char *id)
{
    mw_app *app = mw_app_find(id);

    if (app == NULL)
        return;
    if (app->open) {
        mw_app_restore(app);
        return;
    }
    if (app->open_window != NULL)
        app->open_window(app);
    mw_desktop_panel_changed();
}

void mw_app_focus(mw_app *app)
{
    int idx;

    if (app == NULL || !app->open)
        return;
    idx = mw_app_index_of(app);
    mw_wm_focus_window(&global_wm, idx);
    mw_app_sync_all_wm();
}

void mw_app_minimize(mw_app *app)
{
    if (app == NULL || !app->open)
        return;
    mw_wm_minimize_window(&global_wm, mw_app_index_of(app));
    mw_app_sync_all_wm();
}

void mw_app_restore(mw_app *app)
{
    if (app == NULL || !app->open)
        return;
    mw_wm_restore_window(&global_wm, mw_app_index_of(app));
    mw_app_sync_all_wm();
}

void mw_app_toggle_maximize(mw_app *app)
{
    if (app == NULL || !app->open)
        return;
    mw_wm_toggle_maximize(&global_wm, mw_app_index_of(app));
    mw_app_sync_all_wm();
}

void mw_app_snap(mw_app *app, mw_wm_snap_zone zone)
{
    if (app == NULL || !app->open)
        return;
    mw_wm_snap_window(&global_wm, mw_app_index_of(app), zone);
    mw_app_sync_all_wm();
}

void mw_app_close(mw_app *app)
{
    if (app == NULL || !app->open)
        return;
    mw_wm_close_window(&global_wm, mw_app_index_of(app));
    if (app->close != NULL)
        app->close(app);
    GrDestroyWindow(app->wid);
    app->wid = 0;
    app->open = false;
    mw_desktop_panel_changed();
}

void mw_ui_redraw_all(void)
{
    int index;

    mw_desktop_redraw_all();
    for (index = 0; index < app_total; index++) {
        mw_app *app = app_table[index];
        if (app != NULL && app->open && app->draw != NULL)
            app->draw(app);
    }
}
