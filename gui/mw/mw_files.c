/* ReUnix project code; not part of original Research Unix V7.
 *
 * UFiles: UDE File Manager.  Browses directories with V7 syscalls
 * and opens files in the in-process Editor or Archive Manager.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <v7_sys.h>

#include "mw/mw_fs.h"
#include "mw/mw_inpututil.h"
#include "mw/mw_shellutil.h"
#include "mw/mw_theme.h"
#include "mw/mw_ui.h"
#include "mw/mw_v7host.h"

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
    bool ctx_open;
    int ctx_x;
    int ctx_y;
    mw_click_tracker clicks;
    char status[64];
} files_state;

#define FILES_CTX_W 144
#define FILES_CTX_ITEM_H 24
#define FILES_CTX_COUNT 5
#define FILES_CTX_H (FILES_CTX_COUNT * FILES_CTX_ITEM_H + 8)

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
    const mw_theme_palette *th = mw_theme_current();
    GR_WINDOW_ID wid = state->app->wid;
    int row;

    mw_fill_rect(wid, mw_gc, 0, 0, FILES_WIDTH, FILES_HEIGHT, th->window_bg);
    mw_fill_rect(wid, mw_gc, 0, 0, FILES_WIDTH, FILES_TOOLBAR_H, th->panel);
    mw_draw_button(wid, mw_gc, 8, 4, 52, 24, "Up", false, false);
    mw_draw_button(wid, mw_gc, 66, 4, 56, 24, "Root", false, false);
    mw_draw_button(wid, mw_gc, 128, 4, 56, 24, "/tmp", false, false);
    mw_draw_button(wid, mw_gc, 190, 4, 68, 24, "NewFile", false, true);
    mw_draw_button(wid, mw_gc, 264, 4, 62, 24, "Delete", false, false);
    mw_draw_button(wid, mw_gc, 332, 4, 70, 24, "Refresh", false, false);

    mw_fill_rect(wid, mw_gc, 0, FILES_TOOLBAR_H, FILES_WIDTH, FILES_PATH_H, th->toolbar_bg);
    mw_draw_text_limited(wid, mw_gc, 10, FILES_TOOLBAR_H + 4, mw_fs_cwd(), 60, th->window_text);

    for (row = 0; row < FILES_VISIBLE && state->scroll + row < state->count; row++) {
        int index = state->scroll + row;
        mw_dir_entry *entry = &state->entries[index];
        int y = FILES_TOP + row * FILES_ROW_HEIGHT;
        char label[48];

        if (index == state->selected)
            mw_fill_rect(wid, mw_gc, 0, y - 2, FILES_WIDTH, FILES_ROW_HEIGHT, th->select);
        if (entry->is_dir)
            (void)snprintf(label, sizeof(label), "[DIR]  %s", entry->name);
        else
            (void)snprintf(label, sizeof(label), "       %s", entry->name);

        mw_draw_text_limited(wid, mw_gc, 10, y, label, 46,
                             index == state->selected ? th->select_text : th->window_text);
        if (!entry->is_dir) {
            char size[20];
            (void)snprintf(size, sizeof(size), "%ld B", (long)entry->size);
            mw_draw_text_right(wid, mw_gc, FILES_WIDTH - 12, y, size,
                               index == state->selected ? th->select_text : th->muted);
        }
    }
    if (state->count == 0)
        mw_draw_text(wid, mw_gc, 12, FILES_TOP + 8, "(empty directory)", th->muted);

    mw_fill_rect(wid, mw_gc, 0, FILES_HEIGHT - 22, FILES_WIDTH, 22, th->panel_hi);
    mw_draw_text_limited(wid, mw_gc, 10, FILES_HEIGHT - 19, state->status, 62,
                         th->panel_text);

    if (state->ctx_open) {
        static const char *const ctx_labels[FILES_CTX_COUNT] = {
            "Open", "Edit in UEditor", "New File", "Delete", "Refresh"
        };
        int cx = state->ctx_x;
        int cy = state->ctx_y;
        int item;

        if (cx + FILES_CTX_W > FILES_WIDTH - 4)
            cx = FILES_WIDTH - FILES_CTX_W - 4;
        if (cy + FILES_CTX_H > FILES_HEIGHT - 24)
            cy = FILES_HEIGHT - 24 - FILES_CTX_H;
        if (cx < 4)
            cx = 4;
        if (cy < FILES_TOOLBAR_H + 2)
            cy = FILES_TOOLBAR_H + 2;
        state->ctx_x = cx;
        state->ctx_y = cy;

        mw_fill_rect(wid, mw_gc, cx, cy, FILES_CTX_W, FILES_CTX_H, th->menu);
        mw_frame_rect(wid, mw_gc, cx, cy, FILES_CTX_W, FILES_CTX_H, th->accent);
        for (item = 0; item < FILES_CTX_COUNT; item++) {
            mw_draw_text(wid, mw_gc, cx + 10, cy + 6 + item * FILES_CTX_ITEM_H,
                         ctx_labels[item], th->menu_text);
        }
    }
    GrFlush();
}

static void files_draw_cb(mw_app *app)
{
    files_draw((files_state *)app->data);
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

static void files_new_file(files_state *state)
{
    char resolved[MW_PATH_MAX];

    mw_fs_resolve(resolved, (int)sizeof(resolved), "note.txt");
    if (mw_fs_writefile(resolved, "ReUnix note\n", 12) >= 0)
        files_reload(state);
}

static void files_delete_selected(files_state *state)
{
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
}

static void files_clamp_scroll(files_state *state)
{
    int max_scroll = state->count > FILES_VISIBLE ? state->count - FILES_VISIBLE : 0;

    if (state->scroll < 0)
        state->scroll = 0;
    if (state->scroll > max_scroll)
        state->scroll = max_scroll;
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
        if ((event->button.changebuttons & GR_BUTTON_SCROLLUP) != 0) {
            state->ctx_open = false;
            state->scroll -= 3;
            files_clamp_scroll(state);
            files_draw(state);
            return;
        } else if ((event->button.changebuttons & GR_BUTTON_SCROLLDN) != 0) {
            state->ctx_open = false;
            state->scroll += 3;
            files_clamp_scroll(state);
            files_draw(state);
            return;
        }

        if (state->ctx_open) {
            if (x >= state->ctx_x && x < state->ctx_x + FILES_CTX_W &&
                y >= state->ctx_y + 4 && y < state->ctx_y + FILES_CTX_H - 4) {
                int item = (y - (state->ctx_y + 4)) / FILES_CTX_ITEM_H;
                state->ctx_open = false;
                if (item == 0) {
                    files_activate(state);
                    return;
                } else if (item == 1 && state->selected >= 0 &&
                           state->selected < state->count &&
                           !state->entries[state->selected].is_dir) {
                    mw_editor_open_path(state->entries[state->selected].name);
                } else if (item == 2) {
                    files_new_file(state);
                } else if (item == 3) {
                    files_delete_selected(state);
                } else if (item == 4) {
                    files_reload(state);
                }
                files_draw(state);
                return;
            }
            state->ctx_open = false;
            files_draw(state);
            if ((event->button.buttons & GR_BUTTON_R) == 0)
                return;
        }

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
                files_new_file(state);
                files_draw(state);
            } else if (x >= 264 && x < 326) {
                files_delete_selected(state);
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
                if ((event->button.buttons & GR_BUTTON_R) != 0) {
                    state->ctx_open = true;
                    state->ctx_x = x;
                    state->ctx_y = y;
                    files_draw(state);
                    return;
                }
                files_draw(state);
                if ((event->button.buttons & GR_BUTTON_L) != 0 &&
                    mw_click_is_double(&state->clicks, index, x, y,
                                       mw_v7host_ticks_ms())) {
                    files_activate(state);
                }
            }
        }
    } else if (event->type == GR_EVENT_TYPE_KEY_DOWN && event->keystroke.wid == app->wid) {
        GR_KEY key = event->keystroke.ch;

        if (key == MWKEY_ESCAPE && state->ctx_open) {
            state->ctx_open = false;
            files_draw(state);
        } else if (key == MWKEY_PAGEUP) {
            state->scroll -= FILES_VISIBLE;
            files_clamp_scroll(state);
            if (state->selected >= state->scroll + FILES_VISIBLE)
                state->selected = state->scroll + FILES_VISIBLE - 1;
            files_draw(state);
        } else if (key == MWKEY_PAGEDOWN) {
            state->scroll += FILES_VISIBLE;
            files_clamp_scroll(state);
            if (state->selected < state->scroll && state->scroll < state->count)
                state->selected = state->scroll;
            files_draw(state);
        } else if (key == MWKEY_DOWN) {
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
    files_app.title = "UFiles";
    files_app.subtitle = "Browse V7 filesystem";
    files_app.data = &files;
    files_app.open_window = files_open;
    files_app.draw = files_draw_cb;
    files_app.event = files_event;
    mw_app_register(&files_app);
}
