/* ReUnix project code; not part of original Research Unix V7.
 *
 * Text editor over the V7 filesystem calls: load, edit and save a small
 * file without exec'ing an external editor.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "mw/mw_fs.h"
#include "mw/mw_shellutil.h"
#include "mw/mw_ui.h"

#define EDITOR_WIDTH 380
#define EDITOR_HEIGHT 300
#define EDITOR_LINE_HEIGHT 15
#define EDITOR_TOP 22
#define EDITOR_VISIBLE 16
#define EDITOR_BUFFER MW_FS_MAX_FILE

typedef struct editor_state {
    mw_app *app;
    char buffer[EDITOR_BUFFER + 1];
    int length;
    int cursor;
    char path[MW_PATH_MAX];
    bool dirty;
    char status[48];
} editor_state;

static mw_app editor_app;
static editor_state editor;

static void editor_draw(editor_state *state)
{
    GR_WINDOW_ID wid = state->app->wid;
    const char *shown = state->path[0] != '\0' ? state->path : "(no file)";
    int index = 0;
    int row = 0;

    mw_fill_rect(wid, mw_gc, 0, 0, EDITOR_WIDTH, EDITOR_HEIGHT, MW_COLOR_WINDOW);
    mw_fill_rect(wid, mw_gc, 0, 0, EDITOR_WIDTH, 20, MW_COLOR_PANEL_HI);
    mw_draw_text_limited(wid, mw_gc, 6, 3, shown, (EDITOR_WIDTH - 90) / mw_char_width,
                         MW_COLOR_PANEL_TEXT);
    mw_draw_text_right(wid, mw_gc, EDITOR_WIDTH - 6, 3, state->dirty ? "modified" : "saved",
                       state->dirty ? GR_RGB(255, 214, 120) : MW_COLOR_TERM_FG);

    while (index < state->length && row < EDITOR_VISIBLE) {
        char text[64];
        int length = 0;

        while (index < state->length && state->buffer[index] != '\n' &&
               length < (int)sizeof(text) - 1) {
            if (state->buffer[index] != '\r')
                text[length++] = state->buffer[index];
            index++;
        }
        text[length] = '\0';
        mw_draw_text(wid, mw_gc, 6, EDITOR_TOP + row * EDITOR_LINE_HEIGHT, text,
                     MW_COLOR_TEXT);
        row++;
        if (index < state->length && state->buffer[index] == '\n')
            index++;
    }
    if (state->length == 0)
        mw_draw_text(wid, mw_gc, 6, EDITOR_TOP, "(empty)", MW_COLOR_MUTED);

    mw_fill_rect(wid, mw_gc, 0, EDITOR_HEIGHT - 16, EDITOR_WIDTH, 16, MW_COLOR_PANEL_HI);
    mw_draw_text_limited(wid, mw_gc, 6, EDITOR_HEIGHT - 14, state->status,
                         (EDITOR_WIDTH - 12) / mw_char_width, MW_COLOR_PANEL_TEXT);
    GrFlush();
}

static void editor_set_status(editor_state *state, const char *text)
{
    (void)snprintf(state->status, sizeof(state->status), "%s", text);
}

static void editor_load(editor_state *state, const char *name)
{
    char resolved[MW_PATH_MAX];
    int length;

    mw_fs_resolve(resolved, (int)sizeof(resolved), name);
    length = mw_fs_readfile(resolved, state->buffer, EDITOR_BUFFER + 1);
    if (length < 0) {
        state->length = 0;
        state->cursor = 0;
        state->buffer[0] = '\0';
        state->path[0] = '\0';
        state->dirty = false;
        editor_set_status(state, "cannot open file");
        return;
    }
    state->length = length;
    state->cursor = length;
    state->dirty = false;
    strncpy(state->path, resolved, sizeof(state->path) - 1);
    state->path[sizeof(state->path) - 1] = '\0';
    editor_set_status(state, "Ctrl+S save   Ctrl+Q close");
}

static void editor_save(editor_state *state)
{
    if (state->path[0] == '\0') {
        editor_set_status(state, "no file name; open a file from Files");
        return;
    }
    if (mw_fs_writefile(state->path, state->buffer, state->length) < 0)
        editor_set_status(state, "save failed");
    else {
        state->dirty = false;
        editor_set_status(state, "saved");
    }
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
        GrSetFocus(app->wid);
    } else if (event->type == GR_EVENT_TYPE_KEY_DOWN && event->keystroke.wid == app->wid) {
        GR_KEY key = event->keystroke.ch;

        if (key == 19) { /* Ctrl-S */
            editor_save(state);
        } else if (key == 17) { /* Ctrl-Q */
            mw_app_close(app);
            return;
        } else if (key == MWKEY_ENTER) {
            editor_insert(state, '\n');
        } else if (key == MWKEY_BACKSPACE) {
            editor_backspace(state);
        } else if (key == MWKEY_TAB) {
            editor_insert(state, '\t');
        } else if (key >= 32 && key < 127) {
            editor_insert(state, (char)key);
        }
        editor_draw(state);
    }
}

static void editor_open(mw_app *app)
{
    app->x = 160;
    app->y = 80;
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       EDITOR_WIDTH, EDITOR_HEIGHT, MW_COLOR_WINDOW))
        return;
    editor.app = app;
    GrSetFocus(app->wid);
    editor_draw(&editor);
}

static void editor_register_app(void)
{
    memset(&editor_app, 0, sizeof(editor_app));
    memset(&editor, 0, sizeof(editor));
    editor_app.id = "editor";
    editor_app.title = "Editor";
    editor_app.data = &editor;
    editor_app.open_window = editor_open;
    editor_app.event = editor_event;
    mw_app_register(&editor_app);
}

void mw_editor_register(void)
{
    editor_register_app();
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
