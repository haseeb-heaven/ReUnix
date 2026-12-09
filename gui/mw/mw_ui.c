/* ReUnix project code; not part of original Research Unix V7.
 *
 * Shared desktop UI helpers: graphics context, text metrics, drawing and
 * the fixed application registry.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <v7_sys.h>

#include "mw/mw_ui.h"

GR_GC_ID mw_gc;
GR_FONT_ID mw_font;
int mw_char_width = 8;
int mw_char_height = 16;

static int log_fd = -1;
static mw_app *app_table[MW_MAX_APPS];
static int app_total;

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
    return true;
}

void mw_app_launch(const char *id)
{
    mw_app *app = mw_app_find(id);

    if (app == NULL)
        return;
    if (app->open) {
        mw_app_focus(app);
        return;
    }
    if (app->open_window != NULL)
        app->open_window(app);
    mw_desktop_panel_changed();
}

void mw_app_focus(mw_app *app)
{
    if (app == NULL || !app->open)
        return;
    GrRaiseWindow(app->wid);
    GrSetFocus(app->wid);
}

void mw_app_close(mw_app *app)
{
    if (app == NULL || !app->open)
        return;
    if (app->close != NULL)
        app->close(app);
    GrDestroyWindow(app->wid);
    app->wid = 0;
    app->open = false;
    mw_desktop_panel_changed();
}
