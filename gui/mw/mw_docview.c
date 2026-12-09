/* ReUnix project code; not part of original Research Unix V7.
 *
 * UDocumentViewer: Text/document reader for AT&T Unix system documents and logs
 * with preset shortcuts, PageUp/PageDown & mouse-wheel scrolling, and on-demand
 * heap allocation.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mw/mw_fs.h"
#include "mw/mw_theme.h"
#include "mw/mw_ui.h"

#define DOC_WIDTH 640
#define DOC_HEIGHT 440
#define DOC_BUF_MAX 16384
#define DOC_VISIBLE_LINES 20
#define DOC_MAX_LINES 512

typedef struct docview_state {
    char buf[DOC_BUF_MAX];
    const char *lines[DOC_MAX_LINES];
    int line_lens[DOC_MAX_LINES];
    int line_count;
    int scroll;
    char path[96];
} docview_state;

static mw_app doc_app;
static docview_state *doc_data;
static const char *const doc_presets[4] = {
    "/etc/motd", "/etc/passwd", "/etc/rc", "/tmp/mw.log"
};

static void doc_load(const char *path)
{
    int len;
    int i;
    int start = 0;

    if (doc_data == NULL || path == NULL)
        return;
    (void)snprintf(doc_data->path, sizeof(doc_data->path), "%s", path);
    doc_data->line_count = 0;
    doc_data->scroll = 0;
    len = mw_fs_readfile(path, doc_data->buf, DOC_BUF_MAX - 1);
    if (len < 0) {
        (void)snprintf(doc_data->buf, sizeof(doc_data->buf), "Cannot read %s", path);
        doc_data->lines[0] = doc_data->buf;
        doc_data->line_lens[0] = (int)strlen(doc_data->buf);
        doc_data->line_count = 1;
        return;
    }
    doc_data->buf[len] = '\0';
    for (i = 0; i <= len && doc_data->line_count < DOC_MAX_LINES; i++) {
        if (i == len || doc_data->buf[i] == '\n') {
            doc_data->lines[doc_data->line_count] = doc_data->buf + start;
            doc_data->line_lens[doc_data->line_count] = i - start;
            doc_data->line_count++;
            start = i + 1;
        }
    }
}

static void doc_draw(mw_app *app)
{
    const mw_theme_palette *th = mw_theme_current();
    GR_WINDOW_ID wid = app->wid;
    char status[80];
    int row;
    int i;

    if (doc_data == NULL)
        return;
    mw_fill_rect(wid, mw_gc, 0, 0, DOC_WIDTH, DOC_HEIGHT, th->window_bg);
    mw_fill_rect(wid, mw_gc, 0, 0, DOC_WIDTH, 34, th->panel);
    for (i = 0; i < 4; i++) {
        bool act = (strcmp(doc_data->path, doc_presets[i]) == 0);
        mw_draw_button(wid, mw_gc, 8 + i * 116, 5, 110, 24, doc_presets[i], act, act);
    }
    mw_draw_button(wid, mw_gc, DOC_WIDTH - 134, 5, 60, 24, "PgUp", false, false);
    mw_draw_button(wid, mw_gc, DOC_WIDTH - 68, 5, 60, 24, "PgDn", false, false);

    mw_fill_rect(wid, mw_gc, 0, 34, DOC_WIDTH, 22, th->toolbar_bg);
    mw_draw_text_limited(wid, mw_gc, 10, 37, doc_data->path, 74, th->window_text);

    for (row = 0; row < DOC_VISIBLE_LINES && doc_data->scroll + row < doc_data->line_count; row++) {
        char line_buf[76];
        int idx = doc_data->scroll + row;
        int n = doc_data->line_lens[idx];
        int y = 62 + row * 17;

        if (n >= (int)sizeof(line_buf))
            n = (int)sizeof(line_buf) - 1;
        if (n > 0)
            memcpy(line_buf, doc_data->lines[idx], (size_t)n);
        line_buf[n] = '\0';
        mw_draw_text(wid, mw_gc, 12, y, line_buf, th->window_text);
    }

    mw_fill_rect(wid, mw_gc, 0, DOC_HEIGHT - 22, DOC_WIDTH, 22, th->panel_hi);
    (void)snprintf(status, sizeof(status), "Lines %d-%d of %d   (%s)",
                   doc_data->line_count > 0 ? doc_data->scroll + 1 : 0,
                   doc_data->scroll + DOC_VISIBLE_LINES < doc_data->line_count
                       ? doc_data->scroll + DOC_VISIBLE_LINES
                       : doc_data->line_count,
                   doc_data->line_count, doc_data->path);
    mw_draw_text_limited(wid, mw_gc, 10, DOC_HEIGHT - 19, status, 76, th->panel_text);
    GrFlush();
}

static void doc_scroll_by(mw_app *app, int delta)
{
    int max_s;

    if (doc_data == NULL)
        return;
    max_s = doc_data->line_count > DOC_VISIBLE_LINES
                ? (doc_data->line_count - DOC_VISIBLE_LINES)
                : 0;
    doc_data->scroll += delta;
    if (doc_data->scroll < 0)
        doc_data->scroll = 0;
    if (doc_data->scroll > max_s)
        doc_data->scroll = max_s;
    doc_draw(app);
}

static void doc_event(mw_app *app, GR_EVENT *event)
{
    if (event->type == GR_EVENT_TYPE_EXPOSURE && event->exposure.wid == app->wid) {
        doc_draw(app);
    } else if (event->type == GR_EVENT_TYPE_BUTTON_DOWN && event->button.wid == app->wid) {
        int x = event->button.x;
        int y = event->button.y;

        GrSetFocus(app->wid);
        if ((event->button.changebuttons & GR_BUTTON_SCROLLUP) != 0) {
            doc_scroll_by(app, -4);
            return;
        } else if ((event->button.changebuttons & GR_BUTTON_SCROLLDN) != 0) {
            doc_scroll_by(app, 4);
            return;
        }
        if (y < 34) {
            if (x >= DOC_WIDTH - 134 && x < DOC_WIDTH - 74) {
                doc_scroll_by(app, -DOC_VISIBLE_LINES);
            } else if (x >= DOC_WIDTH - 68) {
                doc_scroll_by(app, DOC_VISIBLE_LINES);
            } else {
                int idx = (x - 8) / 116;
                if (idx >= 0 && idx < 4) {
                    doc_load(doc_presets[idx]);
                    doc_draw(app);
                }
            }
        }
    } else if (event->type == GR_EVENT_TYPE_KEY_DOWN && event->keystroke.wid == app->wid) {
        GR_KEY k = event->keystroke.ch;
        if (k == MWKEY_UP)
            doc_scroll_by(app, -1);
        else if (k == MWKEY_DOWN)
            doc_scroll_by(app, 1);
        else if (k == MWKEY_PAGEUP)
            doc_scroll_by(app, -DOC_VISIBLE_LINES);
        else if (k == MWKEY_PAGEDOWN)
            doc_scroll_by(app, DOC_VISIBLE_LINES);
    }
}

static void doc_open(mw_app *app)
{
    app->x = 290;
    app->y = 100;
    if (doc_data == NULL) {
        doc_data = (docview_state *)calloc(1, sizeof(*doc_data));
        if (doc_data == NULL)
            return;
    }
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       DOC_WIDTH, DOC_HEIGHT, MW_COLOR_WINDOW))
        return;
    doc_load("/etc/motd");
    doc_draw(app);
}

static void doc_close(mw_app *app)
{
    (void)app;
    if (doc_data != NULL) {
        free(doc_data);
        doc_data = NULL;
    }
}

void mw_docview_register(void)
{
    memset(&doc_app, 0, sizeof(doc_app));
    doc_app.id = "docview";
    doc_app.title = "UDocumentViewer";
    doc_app.subtitle = "Read Unix docs & logs";
    doc_app.open_window = doc_open;
    doc_app.draw = doc_draw;
    doc_app.event = doc_event;
    doc_app.close = doc_close;
    mw_app_register(&doc_app);
}
