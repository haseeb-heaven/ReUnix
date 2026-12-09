/* ReUnix project code; not part of original Research Unix V7.
 *
 * KDE Dolphin-inspired File Manager: browses directories with V7 syscalls
 * and opens files in the in-process Editor or Archive Manager.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <v7_sys.h>

#include "mw/mw_fs.h"
#include "mw/mw_shellutil.h"
#include "mw/mw_ui.h"

#define FILES_WIDTH 520
#define FILES_HEIGHT 380
#define FILES_TOOLBAR_H 32
#define FILES_PATH_H 24
#define FILES_TOP 62
#define FILES_ROW_HEIGHT 20
#define FILES_VISIBLE 14

typedef struct files_state {
    mw_app *app;
    mw_dir_entry entries[MW_FS_MAX_ENTRIES];
    int count;
    int selected;
    int scroll;
    char status[64];
} files_state;

static mw_app files_app;
static files_state files;

static bool ends_with(const char *s, const char *suffix)
{
    size_t sl = strlen(s);
    size_t fl = strlen(suffix);
    return sl >= fl && strcmp(s + sl - fl, suffix) == 0;
}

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
    (void)snprintf(state->status, sizeof(state->status), "%d items in %s",
                   count, mw_fs_cwd());
}

static void files_draw(files_state *state)
{
    GR_WINDOW_ID wid = state->app->wid;
    int row;

    mw_fill_rect(wid, mw_gc, 0, 0, FILES_WIDTH, FILES_HEIGHT, MW_COLOR_WINDOW);
    mw_fill_rect(wid, mw_gc, 0, 0, FILES_WIDTH, FILES_TOOLBAR_H, MW_COLOR_PANEL);
    mw_draw_button(wid, mw_gc, 8, 4, 52, 24, "Up", false, false);
    mw_draw_button(wid, mw_gc, 66, 4, 56, 24, "Root", false, false);
    mw_draw_button(wid, mw_gc, 128, 4, 56, 24, "/tmp", false, false);
    mw_draw_button(wid, mw_gc, 190, 4, 68, 24, "NewFile", false, true);
    mw_draw_button(wid, mw_gc, 264, 4, 62, 24, "Delete", false, false);
    mw_draw_button(wid, mw_gc, 332, 4, 70, 24, "Refresh", false, false);

    mw_fill_rect(wid, mw_gc, 0, FILES_TOOLBAR_H, FILES_WIDTH, FILES_PATH_H, MW_COLOR_TOOLBAR);
    mw_draw_text_limited(wid, mw_gc, 10, FILES_TOOLBAR_H + 4, mw_fs_cwd(), 60, MW_COLOR_TEXT);

    for (row = 0; row < FILES_VISIBLE && state->scroll + row < state->count; row++) {
        int index = state->scroll + row;
        mw_dir_entry *entry = &state->entries[index];
        int y = FILES_TOP + row * FILES_ROW_HEIGHT;
        char label[48];

        if (index == state->selected)
            mw_fill_rect(wid, mw_gc, 0, y - 2, FILES_WIDTH, FILES_ROW_HEIGHT, MW_COLOR_SELECT);
        if (entry->is_dir)
            (void)snprintf(label, sizeof(label), "[DIR]  %s", entry->name);
        else
            (void)snprintf(label, sizeof(label), "       %s", entry->name);

        mw_draw_text_limited(wid, mw_gc, 10, y, label, 46,
                             index == state->selected ? GR_RGB(255, 255, 255) : MW_COLOR_TEXT);
        if (!entry->is_dir) {
            char size[20];
            (void)snprintf(size, sizeof(size), "%ld B", (long)entry->size);
            mw_draw_text_right(wid, mw_gc, FILES_WIDTH - 12, y, size,
                               index == state->selected ? GR_RGB(230, 240, 255)
                                                        : MW_COLOR_MUTED);
        }
    }
    if (state->count == 0)
        mw_draw_text(wid, mw_gc, 12, FILES_TOP + 8, "(empty directory)", MW_COLOR_MUTED);

    mw_fill_rect(wid, mw_gc, 0, FILES_HEIGHT - 22, FILES_WIDTH, 22, MW_COLOR_PANEL_HI);
    mw_draw_text_limited(wid, mw_gc, 10, FILES_HEIGHT - 19, state->status, 62,
                         MW_COLOR_PANEL_TEXT);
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
    } else if (ends_with(entry->name, ".tar")) {
        mw_archive_open_path(entry->name);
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
        int x = event->button.x;
        int y = event->button.y;

        GrSetFocus(app->wid);
        if (y < FILES_TOOLBAR_H) {
            if (x >= 8 && x < 60) {
                files_up(state);
            } else if (x >= 66 && x < 122) {
                if (mw_fs_chdir("/") == 0)
                    files_reload(state);
                files_draw(state);
            } else if (x >= 128 && x < 184) {
                if (mw_fs_chdir("/tmp") == 0)
                    files_reload(state);
                files_draw(state);
            } else if (x >= 190 && x < 258) {
                char resolved[MW_PATH_MAX];
                mw_fs_resolve(resolved, (int)sizeof(resolved), "note.txt");
                if (mw_fs_writefile(resolved, "ReUnix note\n", 12) >= 0)
                    files_reload(state);
                files_draw(state);
            } else if (x >= 264 && x < 326) {
                if (state->selected >= 0 && state->selected < state->count &&
                    !state->entries[state->selected].is_dir) {
                    char resolved[MW_PATH_MAX];
                    mw_fs_resolve(resolved, (int)sizeof(resolved),
                                  state->entries[state->selected].name);
                    if (v7_unlink(resolved) == 0)
                        files_reload(state);
                    else
                        (void)snprintf(state->status, sizeof(state->status),
                                       "Delete denied or failed");
                }
                files_draw(state);
            } else if (x >= 332 && x < 402) {
                files_reload(state);
                files_draw(state);
            }
        } else if (y >= FILES_TOP && y < FILES_HEIGHT - 22) {
            int row = (y - FILES_TOP + 2) / FILES_ROW_HEIGHT;
            int index = state->scroll + row;
            if (row >= 0 && index >= 0 && index < state->count) {
                state->selected = index;
                files_activate(state);
            }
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
    app->x = 220;
    app->y = 90;
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       FILES_WIDTH, FILES_HEIGHT, MW_COLOR_WINDOW))
        return;
    files.app = app;
    files_reload(&files);
    GrSetFocus(app->wid);
    files_draw(&files);
}

void mw_fileman_register(void)
{
    memset(&files_app, 0, sizeof(files_app));
    memset(&files, 0, sizeof(files));
    files_app.id = "files";
    files_app.title = "Files";
    files_app.subtitle = "Browse V7 filesystem";
    files_app.data = &files;
    files_app.open_window = files_open;
    files_app.event = files_event;
    mw_app_register(&files_app);
}
