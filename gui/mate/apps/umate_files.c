/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "umate/umate_app.h"
#include "umate/umate_fs.h"
#include "umate/umate_theme.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct files_state {
    char cwd[UMATE_PATH_MAX];
    umate_dir_entry entries[UMATE_FS_MAX_ENTRIES];
    int count;
    int selected;
    int scroll;
    char status[80];
} files_state;

static umate_app files_app;
static files_state *fs_data;

static const char *const places_paths[6] = {
    "/home/reunix", "/", "/tmp", "/etc", "/usr", "/bin"
};

static const char *const places_labels[6] = {
    "Home", "Root /", "/tmp", "/etc", "/usr", "/bin"
};

static void files_reload(void)
{
    if (fs_data == NULL)
        return;
    fs_data->count = umate_fs_listdir(fs_data->cwd, fs_data->entries, UMATE_FS_MAX_ENTRIES);
    if (fs_data->count < 0)
        fs_data->count = 0;
    if (fs_data->selected >= fs_data->count)
        fs_data->selected = fs_data->count - 1;
    fs_data->scroll = 0;
    (void)snprintf(fs_data->status, sizeof(fs_data->status), "%d items in %s",
                   fs_data->count, fs_data->cwd);
}

static void files_open_selected(void)
{
    char next[UMATE_PATH_MAX];
    const umate_dir_entry *e;

    if (fs_data == NULL || fs_data->selected < 0 || fs_data->selected >= fs_data->count)
        return;
    e = &fs_data->entries[fs_data->selected];
    if (strcmp(e->name, ".") == 0)
        return;
    if (strcmp(e->name, "..") == 0) {
        char *slash = strrchr(fs_data->cwd, '/');
        if (slash != NULL && slash != fs_data->cwd)
            *slash = '\0';
        else
            (void)snprintf(fs_data->cwd, sizeof(fs_data->cwd), "/");
        files_reload();
        return;
    }
    umate_fs_join(next, (int)sizeof(next), fs_data->cwd, e->name);
    if (e->is_dir) {
        (void)snprintf(fs_data->cwd, sizeof(fs_data->cwd), "%s", next);
        files_reload();
    } else if (strstr(e->name, ".tar") != NULL) {
        umate_archive_open_path(next);
    } else if (strstr(e->name, ".ppm") != NULL || strstr(e->name, ".bmp") != NULL) {
        umate_viewer_open_path(next);
    } else {
        umate_editor_open_path(next);
    }
}

static void files_draw(umate_app *app, umate_canvas *cv, int x, int y, int w, int h)
{
    const umate_theme *th = umate_theme_current();
    char row_buf[64];
    int i;
    int vis = (h - 86) / 22;

    (void)app;
    if (fs_data == NULL)
        return;
    umate_fill_rect(cv, x, y, w, h, th->window_bg);
    umate_fill_rect(cv, x, y, w, 34, th->panel);
    umate_draw_button(cv, x + 8, y + 5, 52, 24, "Up", false, false);
    umate_draw_button(cv, x + 66, y + 5, 76, 24, "NewDir", false, false);
    umate_draw_button(cv, x + 148, y + 5, 84, 24, "NewFile", false, true);
    umate_draw_button(cv, x + 238, y + 5, 76, 24, "Delete", false, false);
    umate_draw_button(cv, x + 320, y + 5, 80, 24, "Refresh", false, false);

    /* Path bar */
    umate_fill_rect(cv, x, y + 34, w, 24, th->card);
    umate_draw_text_limited(cv, x + 10, y + 38, fs_data->cwd, (w - 20) / 8, th->window_text);

    /* Left Places Sidebar */
    umate_fill_rect(cv, x, y + 58, 124, h - 80, th->panel_hi);
    umate_draw_text(cv, x + 10, y + 64, "Places", th->accent);
    for (i = 0; i < 6; i++) {
        bool act = (strcmp(fs_data->cwd, places_paths[i]) == 0);
        umate_draw_button(cv, x + 8, y + 84 + i * 30, 108, 24, places_labels[i], act, act);
    }

    /* Right File List */
    for (i = 0; i < vis && fs_data->scroll + i < fs_data->count; i++) {
        int idx = fs_data->scroll + i;
        const umate_dir_entry *e = &fs_data->entries[idx];
        int ry = y + 62 + i * 22;
        bool sel = (idx == fs_data->selected);

        if (sel)
            umate_fill_rect(cv, x + 128, ry, w - 134, 20, th->select);
        umate_draw_icon(cv, x + 134, ry + 2, 16, e->is_dir ? "files" : "editor");
        (void)snprintf(row_buf, sizeof(row_buf), "%-16s %s %7u B",
                       e->name, e->is_dir ? "<DIR>" : "     ", e->size);
        umate_draw_text_limited(cv, x + 158, ry + 2, row_buf, (w - 170) / 8,
                                sel ? th->select_text : th->window_text);
    }

    /* Status bar */
    umate_fill_rect(cv, x, y + h - 22, w, 22, th->panel_hi);
    umate_draw_text_limited(cv, x + 10, y + h - 19, fs_data->status, (w - 20) / 8,
                            th->panel_text);
}

static void files_click(umate_app *app, int rx, int ry, int btn, bool dbl)
{
    int i;

    (void)app;
    (void)btn;
    if (fs_data == NULL)
        return;
    if (ry < 34) {
        if (rx >= 8 && rx < 60) {
            char *slash = strrchr(fs_data->cwd, '/');
            if (slash != NULL && slash != fs_data->cwd)
                *slash = '\0';
            else
                (void)snprintf(fs_data->cwd, sizeof(fs_data->cwd), "/");
            files_reload();
        } else if (rx >= 66 && rx < 142) {
            char dir_path[UMATE_PATH_MAX];
            umate_fs_join(dir_path, (int)sizeof(dir_path), fs_data->cwd, "newdir");
            (void)umate_fs_mkdir(dir_path);
            files_reload();
        } else if (rx >= 148 && rx < 232) {
            char file_path[UMATE_PATH_MAX];
            umate_fs_join(file_path, (int)sizeof(file_path), fs_data->cwd, "note.txt");
            (void)umate_fs_writefile(file_path, "ReUnix AT&T True Unix\n", 22);
            files_reload();
        } else if (rx >= 238 && rx < 314) {
            if (fs_data->selected >= 0 && fs_data->selected < fs_data->count) {
                char target[UMATE_PATH_MAX];
                const char *nm = fs_data->entries[fs_data->selected].name;
                if (strcmp(nm, ".") != 0 && strcmp(nm, "..") != 0) {
                    umate_fs_join(target, (int)sizeof(target), fs_data->cwd, nm);
                    (void)umate_fs_unlink(target);
                    files_reload();
                }
            }
        } else if (rx >= 320 && rx < 400) {
            files_reload();
        }
        return;
    }
    if (rx < 124 && ry >= 84) {
        i = (ry - 84) / 30;
        if (i >= 0 && i < 6 && (ry - 84) % 30 < 24) {
            (void)snprintf(fs_data->cwd, sizeof(fs_data->cwd), "%s", places_paths[i]);
            files_reload();
        }
        return;
    }
    if (rx >= 128 && ry >= 62) {
        int row = (ry - 62) / 22;
        int idx = fs_data->scroll + row;
        if (idx >= 0 && idx < fs_data->count) {
            fs_data->selected = idx;
            if (dbl)
                files_open_selected();
        }
    }
}

static void files_open(umate_app *app)
{
    (void)app;
    if (fs_data == NULL) {
        fs_data = (files_state *)calloc(1, sizeof(*fs_data));
        if (fs_data == NULL)
            return;
        (void)snprintf(fs_data->cwd, sizeof(fs_data->cwd), "%s", umate_fs_cwd());
    }
    files_reload();
}

static void files_close(umate_app *app)
{
    (void)app;
    free(fs_data);
    fs_data = NULL;
}

void umate_files_register(void)
{
    memset(&files_app, 0, sizeof(files_app));
    files_app.id = "files";
    files_app.title = "UFiles";
    files_app.subtitle = "AT&T Unix file manager";
    files_app.cat = UMATE_CAT_SYSTEM;
    files_app.def_w = 640;
    files_app.def_h = 420;
    files_app.open_cb = files_open;
    files_app.draw_cb = files_draw;
    files_app.click_cb = files_click;
    files_app.close_cb = files_close;
    umate_app_register(&files_app);
}
