/* ReUnix project code; not part of original Research Unix V7.
 *
 * UFiles: PCManFM-inspired 2-pane File Explorer over V7 syscalls with Places
 * sidebar, List/Icon view toggle, hidden files filter, Copy/Cut/Paste,
 * Trash (/tmp/.trash), scrolling, and right-click context menu.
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

#define FILES_WIDTH 660
#define FILES_HEIGHT 440
#define FILES_TOOLBAR_H 32
#define FILES_PATH_H 24
#define FILES_SIDEBAR_W 118
#define FILES_TOP 58
#define FILES_ROW_HEIGHT 20
#define FILES_VISIBLE 16

#define FILES_CTX_W 148
#define FILES_CTX_ITEM_H 22
#define FILES_CTX_COUNT 8
#define FILES_CTX_H (FILES_CTX_COUNT * FILES_CTX_ITEM_H + 8)

typedef struct files_state {
    mw_app *app;
    mw_dir_entry entries[MW_FS_MAX_ENTRIES];
    int count;
    int selected;
    int scroll;
    bool icon_view;
    bool show_hidden;
    bool ctx_open;
    int ctx_x;
    int ctx_y;
    char clip_path[MW_PATH_MAX];
    char clip_name[MW_FS_MAX_NAME];
    bool clip_is_cut;
    mw_click_tracker clicks;
    char status[72];
} files_state;

static mw_app files_app;
static files_state files;

static const char *const places_labels[7] = {
    "Home", "Root /", "/tmp", "/etc", "/usr", "/bin", "Trash"
};
static const char *const places_paths[7] = {
    "/home/reunix", "/", "/tmp", "/etc", "/usr", "/bin", "/tmp/.trash"
};

static bool ends_with(const char *s, const char *suffix)
{
    size_t sl = strlen(s);
    size_t fl = strlen(suffix);
    return sl >= fl && strcmp(s + sl - fl, suffix) == 0;
}

static int copy_file_bytes(const char *src, const char *dst)
{
    char buf[512];
    int in_fd = v7_open(src, V7_O_RDONLY);
    int out_fd;
    int n;

    if (in_fd < 0)
        return -1;
    out_fd = v7_creat(dst, 0644);
    if (out_fd < 0) {
        (void)v7_close(in_fd);
        return -1;
    }
    while ((n = v7_read(in_fd, buf, sizeof(buf))) > 0) {
        if (v7_write(out_fd, buf, (size_t)n) != n) {
            (void)v7_close(in_fd);
            (void)v7_close(out_fd);
            return -1;
        }
    }
    (void)v7_close(in_fd);
    (void)v7_close(out_fd);
    return (n < 0) ? -1 : 0;
}

static void files_reload(files_state *state)
{
    mw_dir_entry all[MW_FS_MAX_ENTRIES];
    char path[MW_PATH_MAX];
    int raw_count;
    int out = 0;
    int i;

    strncpy(path, mw_fs_cwd(), sizeof(path) - 1);
    path[sizeof(path) - 1] = '\0';
    raw_count = mw_fs_listdir(path, all, MW_FS_MAX_ENTRIES);
    if (raw_count < 0)
        raw_count = 0;
    for (i = 0; i < raw_count; i++) {
        if (!state->show_hidden && all[i].name[0] == '.')
            continue;
        state->entries[out++] = all[i];
    }
    state->count = out;
    state->selected = 0;
    state->scroll = 0;
    (void)snprintf(state->status, sizeof(state->status), "%d items in %s",
                   out, mw_fs_cwd());
}

static void files_draw(files_state *state)
{
    const mw_theme_palette *th = mw_theme_current();
    GR_WINDOW_ID wid = state->app->wid;
    int i;
    int row;

    mw_fill_rect(wid, mw_gc, 0, 0, FILES_WIDTH, FILES_HEIGHT, th->window_bg);
    mw_fill_rect(wid, mw_gc, 0, 0, FILES_WIDTH, FILES_TOOLBAR_H, th->panel);
    mw_draw_button(wid, mw_gc, 6, 4, 46, 24, "Up", false, false);
    mw_draw_button(wid, mw_gc, 56, 4, 62, 24, "NewDir", false, false);
    mw_draw_button(wid, mw_gc, 122, 4, 66, 24, "NewFile", false, true);
    mw_draw_button(wid, mw_gc, 194, 4, 52, 24, "Copy", false, false);
    mw_draw_button(wid, mw_gc, 250, 4, 48, 24, "Cut", false, false);
    mw_draw_button(wid, mw_gc, 302, 4, 56, 24, "Paste",
                   state->clip_path[0] != '\0', false);
    mw_draw_button(wid, mw_gc, 364, 4, 56, 24, "Trash", false, false);
    mw_draw_button(wid, mw_gc, 426, 4, 66, 24,
                   state->show_hidden ? "Hide.*" : "Show.*", state->show_hidden, false);
    mw_draw_button(wid, mw_gc, 498, 4, 62, 24,
                   state->icon_view ? "List" : "Icons", state->icon_view, false);
    mw_draw_button(wid, mw_gc, 566, 4, 86, 24, "Refresh", false, false);

    mw_fill_rect(wid, mw_gc, 0, FILES_TOOLBAR_H, FILES_WIDTH, FILES_PATH_H, th->toolbar_bg);
    mw_draw_text_limited(wid, mw_gc, 10, FILES_TOOLBAR_H + 4, mw_fs_cwd(), 76, th->window_text);

    /* Left Places Sidebar */
    mw_fill_rect(wid, mw_gc, 0, FILES_TOP, FILES_SIDEBAR_W,
                 FILES_HEIGHT - FILES_TOP - 22, th->panel_hi);
    mw_draw_text(wid, mw_gc, 10, FILES_TOP + 6, "Places", th->accent);
    for (i = 0; i < 7; i++) {
        bool cur = (strcmp(mw_fs_cwd(), places_paths[i]) == 0);
        mw_draw_button(wid, mw_gc, 8, FILES_TOP + 26 + i * 30, FILES_SIDEBAR_W - 16, 24,
                       places_labels[i], cur, cur);
    }

    if (state->icon_view) {
        int col_w = 128;
        int row_h = 74;
        int start_row = state->scroll;
        for (i = 0; i < 16 && start_row * 4 + i < state->count; i++) {
            int idx = start_row * 4 + i;
            mw_dir_entry *entry = &state->entries[idx];
            int col = i % 4;
            int r = i / 4;
            int ix = FILES_SIDEBAR_W + 10 + col * col_w;
            int iy = FILES_TOP + 6 + r * row_h;
            bool sel = (idx == state->selected);

            mw_fill_rect(wid, mw_gc, ix, iy, col_w - 8, row_h - 6,
                         sel ? th->select : th->card);
            mw_frame_rect(wid, mw_gc, ix, iy, col_w - 8, row_h - 6,
                          sel ? th->accent : th->card_border);
            mw_draw_icon_glyph(wid, mw_gc, ix + 44, iy + 8, 28,
                               entry->is_dir ? "files" : "editor");
            mw_draw_text_limited(wid, mw_gc, ix + 6, iy + 44, entry->name, 14,
                                 sel ? th->select_text : th->panel_text);
        }
    } else {
        for (row = 0; row < FILES_VISIBLE && state->scroll + row < state->count; row++) {
            int index = state->scroll + row;
            mw_dir_entry *entry = &state->entries[index];
            int y = FILES_TOP + 4 + row * FILES_ROW_HEIGHT;
            char label[48];

            if (index == state->selected) {
                mw_fill_rect(wid, mw_gc, FILES_SIDEBAR_W + 2, y - 2,
                             FILES_WIDTH - FILES_SIDEBAR_W - 4, FILES_ROW_HEIGHT, th->select);
            }
            if (entry->is_dir)
                (void)snprintf(label, sizeof(label), "[DIR]  %s", entry->name);
            else
                (void)snprintf(label, sizeof(label), "       %s", entry->name);

            mw_draw_text_limited(wid, mw_gc, FILES_SIDEBAR_W + 10, y, label, 44,
                                 index == state->selected ? th->select_text : th->window_text);
            if (!entry->is_dir) {
                char size[24];
                (void)snprintf(size, sizeof(size), "%ld B  %03o",
                               (long)entry->size, (unsigned)(entry->mode & 0777));
                mw_draw_text_right(wid, mw_gc, FILES_WIDTH - 12, y, size,
                                   index == state->selected ? th->select_text : th->muted);
            }
        }
    }
    if (state->count == 0)
        mw_draw_text(wid, mw_gc, FILES_SIDEBAR_W + 16, FILES_TOP + 12,
                     "(empty directory)", th->muted);

    mw_fill_rect(wid, mw_gc, 0, FILES_HEIGHT - 22, FILES_WIDTH, 22, th->panel_hi);
    mw_draw_text_limited(wid, mw_gc, 10, FILES_HEIGHT - 19, state->status, 78,
                         th->panel_text);

    if (state->ctx_open) {
        static const char *const ctx_labels[FILES_CTX_COUNT] = {
            "Open", "Edit in UEditor", "View in UViewer", "Copy",
            "Cut", "Move to Trash", "Delete", "Refresh"
        };
        int cx = state->ctx_x;
        int cy = state->ctx_y;
        int item;

        if (cx + FILES_CTX_W > FILES_WIDTH - 4)
            cx = FILES_WIDTH - FILES_CTX_W - 4;
        if (cy + FILES_CTX_H > FILES_HEIGHT - 24)
            cy = FILES_HEIGHT - 24 - FILES_CTX_H;
        if (cx < FILES_SIDEBAR_W + 4)
            cx = FILES_SIDEBAR_W + 4;
        if (cy < FILES_TOP + 2)
            cy = FILES_TOP + 2;
        state->ctx_x = cx;
        state->ctx_y = cy;

        mw_fill_rect(wid, mw_gc, cx, cy, FILES_CTX_W, FILES_CTX_H, th->menu);
        mw_frame_rect(wid, mw_gc, cx, cy, FILES_CTX_W, FILES_CTX_H, th->accent);
        for (item = 0; item < FILES_CTX_COUNT; item++) {
            mw_draw_text(wid, mw_gc, cx + 10, cy + 5 + item * FILES_CTX_ITEM_H,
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
    } else if (ends_with(entry->name, ".ppm") || ends_with(entry->name, ".bmp")) {
        mw_viewer_open_path(entry->name);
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

static void files_new_dir(files_state *state)
{
    char resolved[MW_PATH_MAX];

    mw_fs_resolve(resolved, (int)sizeof(resolved), "NewFolder");
    if (mw_fs_mkdir(resolved) == 0)
        files_reload(state);
    else
        (void)snprintf(state->status, sizeof(state->status), "Could not create folder");
}

static void files_clip_set(files_state *state, bool is_cut)
{
    if (state->selected < 0 || state->selected >= state->count ||
        state->entries[state->selected].is_dir) {
        (void)snprintf(state->status, sizeof(state->status), "Select a file first");
        return;
    }
    mw_fs_resolve(state->clip_path, (int)sizeof(state->clip_path),
                  state->entries[state->selected].name);
    (void)snprintf(state->clip_name, sizeof(state->clip_name), "%s",
                   state->entries[state->selected].name);
    state->clip_is_cut = is_cut;
    (void)snprintf(state->status, sizeof(state->status), "%s: %s",
                   is_cut ? "Cut" : "Copied", state->clip_name);
}

static void files_paste(files_state *state)
{
    char dst[MW_PATH_MAX];

    if (state->clip_path[0] == '\0')
        return;
    mw_fs_resolve(dst, (int)sizeof(dst), state->clip_name);
    if (strcmp(dst, state->clip_path) == 0)
        mw_fs_resolve(dst, (int)sizeof(dst), "copy.out");
    if (copy_file_bytes(state->clip_path, dst) == 0) {
        if (state->clip_is_cut) {
            (void)v7_unlink(state->clip_path);
            state->clip_path[0] = '\0';
        }
        files_reload(state);
    } else {
        (void)snprintf(state->status, sizeof(state->status), "Paste failed");
    }
}

static void files_trash_selected(files_state *state)
{
    char src[MW_PATH_MAX];
    char dst[MW_PATH_MAX];

    if (state->selected < 0 || state->selected >= state->count ||
        state->entries[state->selected].is_dir)
        return;
    (void)mw_fs_mkdir("/tmp/.trash");
    mw_fs_resolve(src, (int)sizeof(src), state->entries[state->selected].name);
    (void)snprintf(dst, sizeof(dst), "/tmp/.trash/%s",
                   state->entries[state->selected].name);
    if (copy_file_bytes(src, dst) == 0 && v7_unlink(src) == 0) {
        files_reload(state);
        (void)snprintf(state->status, sizeof(state->status), "Moved to /tmp/.trash");
    } else {
        (void)snprintf(state->status, sizeof(state->status), "Trash move failed");
    }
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
    int vis = state->icon_view ? 4 : FILES_VISIBLE;
    int items = state->icon_view ? ((state->count + 3) / 4) : state->count;
    int max_scroll = items > vis ? items - vis : 0;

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
            state->scroll -= state->icon_view ? 1 : 3;
            files_clamp_scroll(state);
            files_draw(state);
            return;
        } else if ((event->button.changebuttons & GR_BUTTON_SCROLLDN) != 0) {
            state->ctx_open = false;
            state->scroll += state->icon_view ? 1 : 3;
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
                } else if (item == 2 && state->selected >= 0 &&
                           state->selected < state->count &&
                           !state->entries[state->selected].is_dir) {
                    mw_viewer_open_path(state->entries[state->selected].name);
                } else if (item == 3) {
                    files_clip_set(state, false);
                } else if (item == 4) {
                    files_clip_set(state, true);
                } else if (item == 5) {
                    files_trash_selected(state);
                } else if (item == 6) {
                    files_delete_selected(state);
                } else if (item == 7) {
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
            if (x >= 6 && x < 52)
                files_up(state);
            else if (x >= 56 && x < 118)
                files_new_dir(state);
            else if (x >= 122 && x < 188)
                files_new_file(state);
            else if (x >= 194 && x < 246)
                files_clip_set(state, false);
            else if (x >= 250 && x < 298)
                files_clip_set(state, true);
            else if (x >= 302 && x < 358)
                files_paste(state);
            else if (x >= 364 && x < 420)
                files_trash_selected(state);
            else if (x >= 426 && x < 492) {
                state->show_hidden = !state->show_hidden;
                files_reload(state);
            } else if (x >= 498 && x < 560) {
                state->icon_view = !state->icon_view;
                state->scroll = 0;
            } else if (x >= 566 && x < 652) {
                files_reload(state);
            }
            files_draw(state);
        } else if (x < FILES_SIDEBAR_W && y >= FILES_TOP + 26) {
            int p = (y - (FILES_TOP + 26)) / 30;
            if (p >= 0 && p < 7) {
                if (p == 6)
                    (void)mw_fs_mkdir("/tmp/.trash");
                if (mw_fs_chdir(places_paths[p]) == 0)
                    files_reload(state);
                files_draw(state);
            }
        } else if (x >= FILES_SIDEBAR_W && y >= FILES_TOP && y < FILES_HEIGHT - 22) {
            int index = -1;
            if (state->icon_view) {
                int col = (x - (FILES_SIDEBAR_W + 10)) / 128;
                int r = (y - (FILES_TOP + 6)) / 74;
                if (col >= 0 && col < 4 && r >= 0)
                    index = (state->scroll + r) * 4 + col;
            } else {
                int row = (y - FILES_TOP - 2) / FILES_ROW_HEIGHT;
                if (row >= 0)
                    index = state->scroll + row;
            }
            if (index >= 0 && index < state->count) {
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
            files_draw(state);
        } else if (key == MWKEY_PAGEDOWN) {
            state->scroll += FILES_VISIBLE;
            files_clamp_scroll(state);
            files_draw(state);
        } else if (key == MWKEY_DOWN) {
            if (state->selected + 1 < state->count)
                state->selected++;
            if (!state->icon_view && state->selected >= state->scroll + FILES_VISIBLE)
                state->scroll = state->selected - FILES_VISIBLE + 1;
            files_draw(state);
        } else if (key == MWKEY_UP) {
            if (state->selected > 0)
                state->selected--;
            if (!state->icon_view && state->selected < state->scroll)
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
    app->x = 180;
    app->y = 60;
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       FILES_WIDTH, FILES_HEIGHT, MW_COLOR_WINDOW))
        return;
    files.app = app;
    mw_click_reset(&files.clicks);
    files_reload(&files);
    files_draw(&files);
}

void mw_fileman_register(void)
{
    memset(&files_app, 0, sizeof(files_app));
    files_app.id = "files";
    files_app.title = "UFiles";
    files_app.subtitle = "2-pane explorer & trash";
    files_app.open_window = files_open;
    files_app.draw = files_draw_cb;
    files_app.event = files_event;
    files_app.data = &files;
    mw_app_register(&files_app);
}
