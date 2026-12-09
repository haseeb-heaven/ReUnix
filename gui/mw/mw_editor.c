/* ReUnix project code; not part of original Research Unix V7.
 *
 * KDE Kate-inspired Text Editor over V7 system calls: load, edit, and
 * save files in-process without exec'ing an external editor.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "mw/mw_fs.h"
#include "mw/mw_shellutil.h"
#include "mw/mw_ui.h"

#define EDITOR_WIDTH 560
#define EDITOR_HEIGHT 400
#define EDITOR_TOOLBAR_H 32
#define EDITOR_HEADER_H 24
#define EDITOR_LINE_HEIGHT 16
#define EDITOR_TOP 60
#define EDITOR_VISIBLE 19
#define EDITOR_GUTTER_W 36
#define EDITOR_BUFFER MW_FS_MAX_FILE

typedef struct editor_state {
    mw_app *app;
    char buffer[EDITOR_BUFFER + 1];
    int length;
    int cursor;
    char path[MW_PATH_MAX];
    bool dirty;
    char status[64];
} editor_state;

static mw_app editor_app;
static editor_state editor;

static void editor_set_status(editor_state *state, const char *text)
{
    (void)snprintf(state->status, sizeof(state->status), "%s", text);
}

static void editor_save(editor_state *state)
{
    if (state->path[0] == '\0')
        (void)snprintf(state->path, sizeof(state->path), "/tmp/untitled.txt");
    if (mw_fs_writefile(state->path, state->buffer, state->length) < 0) {
        editor_set_status(state, "Save failed");
    } else {
        state->dirty = false;
        editor_set_status(state, "Saved");
    }
}

static void editor_draw(editor_state *state)
{
    GR_WINDOW_ID wid = state->app->wid;
    const char *shown = state->path[0] != '\0' ? state->path : "(untitled - /tmp/untitled.txt)";
    int index = 0;
    int row = 0;

    mw_fill_rect(wid, mw_gc, 0, 0, EDITOR_WIDTH, EDITOR_HEIGHT, MW_COLOR_WINDOW);
    mw_fill_rect(wid, mw_gc, 0, 0, EDITOR_WIDTH, EDITOR_TOOLBAR_H, MW_COLOR_PANEL);
    mw_draw_button(wid, mw_gc, 8, 4, 62, 24, "New", false, false);
    mw_draw_button(wid, mw_gc, 76, 4, 62, 24, "Save", false, true);
    mw_draw_button(wid, mw_gc, 144, 4, 62, 24, "Close", false, false);

    mw_fill_rect(wid, mw_gc, 0, EDITOR_TOOLBAR_H, EDITOR_WIDTH, EDITOR_HEADER_H,
                 MW_COLOR_TOOLBAR);
    mw_draw_text_limited(wid, mw_gc, 8, EDITOR_TOOLBAR_H + 4, shown, 50, MW_COLOR_TEXT);
    mw_draw_text_right(wid, mw_gc, EDITOR_WIDTH - 8, EDITOR_TOOLBAR_H + 4,
                       state->dirty ? "MODIFIED" : "SAVED",
                       state->dirty ? MW_COLOR_WARNING : MW_COLOR_SUCCESS);

    mw_fill_rect(wid, mw_gc, 0, EDITOR_TOP - 4, EDITOR_GUTTER_W,
                 EDITOR_HEIGHT - EDITOR_TOP - 18, MW_COLOR_TOOLBAR);

    while (index <= state->length && row < EDITOR_VISIBLE) {
        char text[72];
        char lno[8];
        int length = 0;
        int cursor_col = -1;

        (void)snprintf(lno, sizeof(lno), "%2d", row + 1);
        mw_draw_text(wid, mw_gc, 6, EDITOR_TOP + row * EDITOR_LINE_HEIGHT, lno,
                     MW_COLOR_MUTED);

        while (index < state->length && state->buffer[index] != '\n' &&
               length < (int)sizeof(text) - 1) {
            if (index == state->cursor)
                cursor_col = length;
            if (state->buffer[index] != '\r')
                text[length++] = state->buffer[index];
            index++;
        }
        if (index == state->cursor && cursor_col < 0)
            cursor_col = length;
        text[length] = '\0';
        mw_draw_text(wid, mw_gc, EDITOR_GUTTER_W + 8,
                     EDITOR_TOP + row * EDITOR_LINE_HEIGHT, text, MW_COLOR_TEXT);
        if (cursor_col >= 0) {
            mw_fill_rect(wid, mw_gc,
                         EDITOR_GUTTER_W + 8 + cursor_col * mw_char_width,
                         EDITOR_TOP + row * EDITOR_LINE_HEIGHT + 1, 2, 14,
                         MW_COLOR_SELECT);
        }
        row++;
        if (index < state->length && state->buffer[index] == '\n')
            index++;
        else if (index >= state->length)
            break;
    }

    mw_fill_rect(wid, mw_gc, 0, EDITOR_HEIGHT - 22, EDITOR_WIDTH, 22, MW_COLOR_PANEL_HI);
    mw_draw_text_limited(wid, mw_gc, 8, EDITOR_HEIGHT - 19,
                         state->status[0] ? state->status : "Ctrl+S Save  Ctrl+Q Close",
                         64, MW_COLOR_PANEL_TEXT);
    GrFlush();
}

static void editor_load(editor_state *state, const char *name)
{
    char resolved[MW_PATH_MAX];
    int length;

    mw_fs_resolve(resolved, (int)sizeof(resolved), name);
    length = mw_fs_readfile(resolved, state->buffer, EDITOR_BUFFER);
    if (length < 0) {
        state->length = 0;
        state->cursor = 0;
        state->buffer[0] = '\0';
        state->path[0] = '\0';
        state->dirty = false;
        editor_set_status(state, "Cannot open file");
        return;
    }
    state->length = length;
    state->cursor = length;
    state->dirty = false;
    strncpy(state->path, resolved, sizeof(state->path) - 1);
    state->path[sizeof(state->path) - 1] = '\0';
    editor_set_status(state, "Ctrl+S Save   Ctrl+Q Close");
}

static void editor_insert(editor_state *state, char ch)
{
    if (state->length >= EDITOR_BUFFER)
        return;
    if (state->cursor < 0)
        state->cursor = 0;
    if (state->cursor > state->length)
        state->cursor = state->length;
    memmove(state->buffer + state->cursor + 1, state->buffer + state->cursor,
            (size_t)(state->length - state->cursor));
    state->buffer[state->cursor++] = ch;
    state->length++;
    state->buffer[state->length] = '\0';
    state->dirty = true;
}

static void editor_backspace(editor_state *state)
{
    if (state->cursor <= 0)
        return;
    memmove(state->buffer + state->cursor - 1, state->buffer + state->cursor,
            (size_t)(state->length - state->cursor));
    state->cursor--;
    state->length--;
    state->buffer[state->length] = '\0';
    state->dirty = true;
}

static void editor_event(mw_app *app, GR_EVENT *event)
{
    editor_state *state = (editor_state *)app->data;

    if (event->type == GR_EVENT_TYPE_EXPOSURE && event->exposure.wid == app->wid) {
        editor_draw(state);
    } else if (event->type == GR_EVENT_TYPE_BUTTON_DOWN && event->button.wid == app->wid) {
        int x = event->button.x;
        int y = event->button.y;

        GrSetFocus(app->wid);
        if (y < EDITOR_TOOLBAR_H) {
            if (x >= 8 && x < 70) {
                state->length = 0;
                state->cursor = 0;
                state->buffer[0] = '\0';
                state->path[0] = '\0';
                state->dirty = false;
                editor_set_status(state, "New buffer");
            } else if (x >= 76 && x < 138) {
                editor_save(state);
            } else if (x >= 144 && x < 206) {
                mw_app_close(app);
                return;
            }
            editor_draw(state);
        }
    } else if (event->type == GR_EVENT_TYPE_KEY_DOWN && event->keystroke.wid == app->wid) {
        GR_KEY key = event->keystroke.ch;

        if (key == 19) {
            editor_save(state);
        } else if (key == 17) {
            mw_app_close(app);
            return;
        } else if (key == MWKEY_LEFT && state->cursor > 0) {
            state->cursor--;
        } else if (key == MWKEY_RIGHT && state->cursor < state->length) {
            state->cursor++;
        } else if (key == MWKEY_ENTER) {
            editor_insert(state, '\n');
        } else if (key == MWKEY_BACKSPACE) {
            editor_backspace(state);
        } else if (key == MWKEY_TAB) {
            editor_insert(state, ' ');
        } else if (key >= 32 && key < 127) {
            editor_insert(state, (char)key);
        }
        editor_draw(state);
    }
}

static void editor_open(mw_app *app)
{
    app->x = 280;
    app->y = 70;
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       EDITOR_WIDTH, EDITOR_HEIGHT, MW_COLOR_WINDOW))
        return;
    editor.app = app;
    GrSetFocus(app->wid);
    editor_draw(&editor);
}

void mw_editor_register(void)
{
    memset(&editor_app, 0, sizeof(editor_app));
    memset(&editor, 0, sizeof(editor));
    editor_app.id = "editor";
    editor_app.title = "Editor";
    editor_app.subtitle = "Edit and save text";
    editor_app.data = &editor;
    editor_app.open_window = editor_open;
    editor_app.event = editor_event;
    mw_app_register(&editor_app);
}

void mw_editor_open_path(const char *path)
{
    if (path == NULL)
        return;
    if (!editor_app.open)
        mw_app_launch("editor");
    if (!editor_app.open)
        return;
    editor_load(&editor, path);
    GrSetFocus(editor_app.wid);
    editor_draw(&editor);
}
