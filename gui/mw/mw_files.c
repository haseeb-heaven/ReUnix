/* ReUnix project code; not part of original Research Unix V7.
 *
 * File manager: browses directories with the V7 filesystem calls and opens
 * regular files in the built-in editor.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "mw/mw_fs.h"
#include "mw/mw_shellutil.h"
#include "mw/mw_ui.h"

#define FILES_WIDTH 320
#define FILES_HEIGHT 300
#define FILES_ROW_HEIGHT 18
#define FILES_TOP 26
#define FILES_VISIBLE 14

typedef struct files_state {
    mw_app *app;
    mw_dir_entry entries[MW_FS_MAX_ENTRIES];
    int count;
    int selected;
    int scroll;
} files_state;

static mw_app files_app;
static files_state files;

static void files_reload(files_state *state)
{
    char path[MW_PATH_MAX];
    int count;

    strncpy(path, mw_fs_cwd(), sizeof(path) - 1);
    path[sizeof(path) - 1] = '\0';
    count = mw_fs_listdir(path, state->entries, MW_FS_MAX_ENTRIES);
    if (count < 0)
        count = 0;
    state->count = count;
    state->selected = 0;
    state->scroll = 0;
}

static void files_draw(files_state *state)
{
    GR_WINDOW_ID wid = state->app->wid;
    char header[64];
    int row;

    mw_fill_rect(wid, mw_gc, 0, 0, FILES_WIDTH, FILES_HEIGHT, MW_COLOR_WINDOW);
    mw_fill_rect(wid, mw_gc, 0, 0, FILES_WIDTH, 22, MW_COLOR_PANEL_HI);
    (void)snprintf(header, sizeof(header), "%s", mw_fs_cwd());
    mw_draw_text_limited(wid, mw_gc, 6, 4, header,
                         (FILES_WIDTH - 12) / mw_char_width, MW_COLOR_PANEL_TEXT);

    for (row = 0; row < FILES_VISIBLE && state->scroll + row < state->count; row++) {
        int index = state->scroll + row;
        mw_dir_entry *entry = &state->entries[index];
        int y = FILES_TOP + row * FILES_ROW_HEIGHT;
        char label[40];

        if (index == state->selected)
            mw_fill_rect(wid, mw_gc, 0, y - 2, FILES_WIDTH, FILES_ROW_HEIGHT,
                         MW_COLOR_SELECT);
        if (entry->is_dir)
            (void)snprintf(label, sizeof(label), "[%s]", entry->name);
        else
            (void)snprintf(label, sizeof(label), "%s", entry->name);
        mw_draw_text_limited(wid, mw_gc, 8, y, label,
                             (FILES_WIDTH - 80) / mw_char_width,
                             index == state->selected ? GR_RGB(255, 255, 255)
                                                      : MW_COLOR_TEXT);
        if (!entry->is_dir) {
            char size[16];

            (void)snprintf(size, sizeof(size), "%ld", (long)entry->size);
            mw_draw_text_right(wid, mw_gc, FILES_WIDTH - 8, y, size, MW_COLOR_MUTED);
        }
    }
    if (state->count == 0)
        mw_draw_text(wid, mw_gc, 8, FILES_TOP, "(empty directory)", MW_COLOR_MUTED);
    mw_draw_text(wid, mw_gc, 6, FILES_HEIGHT - 16, "Enter: open   Backspace: up",
                 MW_COLOR_MUTED);
    GrFlush();
}

static void files_activate(files_state *state)
{
    mw_dir_entry *entry;

    if (state->selected < 0 || state->selected >= state->count)
        return;
    entry = &state->entries[state->selected];
    if (entry->is_dir) {
        if (mw_fs_chdir(entry->name) == 0)
            files_reload(state);
    } else {
        mw_editor_open_path(entry->name);
    }
    files_draw(state);
}

static void files_up(files_state *state)
{
    if (strcmp(mw_fs_cwd(), "/") == 0)
        return;
    if (mw_fs_chdir("..") == 0)
        files_reload(state);
    files_draw(state);
}

static void files_event(mw_app *app, GR_EVENT *event)
{
    files_state *state = (files_state *)app->data;

    if (event->type == GR_EVENT_TYPE_EXPOSURE && event->exposure.wid == app->wid) {
        files_draw(state);
    } else if (event->type == GR_EVENT_TYPE_BUTTON_DOWN && event->button.wid == app->wid) {
        int row = (event->button.y - FILES_TOP + 2) / FILES_ROW_HEIGHT;
        int index = state->scroll + row;

        GrSetFocus(app->wid);
        if (row >= 0 && index >= 0 && index < state->count) {
            state->selected = index;
            files_activate(state);
        }
    } else if (event->type == GR_EVENT_TYPE_KEY_DOWN && event->keystroke.wid == app->wid) {
        GR_KEY key = event->keystroke.ch;

        if (key == MWKEY_DOWN) {
            if (state->selected + 1 < state->count)
                state->selected++;
            if (state->selected >= state->scroll + FILES_VISIBLE)
                state->scroll = state->selected - FILES_VISIBLE + 1;
            files_draw(state);
        } else if (key == MWKEY_UP) {
            if (state->selected > 0)
                state->selected--;
            if (state->selected < state->scroll)
                state->scroll = state->selected;
            files_draw(state);
        } else if (key == MWKEY_ENTER) {
            files_activate(state);
        } else if (key == MWKEY_BACKSPACE) {
            files_up(state);
        }
    }
}

static void files_open(mw_app *app)
{
    app->x = 120;
    app->y = 64;
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       FILES_WIDTH, FILES_HEIGHT, MW_COLOR_WINDOW))
        return;
    files.app = app;
    files_reload(&files);
    GrSetFocus(app->wid);
    files_draw(&files);
}

static void files_register_app(void)
{
    memset(&files_app, 0, sizeof(files_app));
    memset(&files, 0, sizeof(files));
    files_app.id = "files";
    files_app.title = "Files";
    files_app.data = &files;
    files_app.open_window = files_open;
    files_app.event = files_event;
    mw_app_register(&files_app);
}

void mw_fileman_register(void)
{
    files_register_app();
}
