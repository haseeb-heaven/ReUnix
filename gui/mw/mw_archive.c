/* ReUnix project code; not part of original Research Unix V7.
 *
 * UArchive: UDE Archive Manager.  Inspect, create and extract POSIX/V7
 * .tar archives in-process using V7 system calls and mw_tar.c (no exec).
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <v7_sys.h>

#include "mw/mw_fs.h"
#include "mw/mw_shellutil.h"
#include "mw/mw_tar.h"
#include "mw/mw_theme.h"
#include "mw/mw_ui.h"

#define ARCHIVE_WIDTH 520
#define ARCHIVE_HEIGHT 360
#define ARCHIVE_TOOLBAR_H 32
#define ARCHIVE_LIST_TOP 62
#define ARCHIVE_ROW_H 18
#define ARCHIVE_VISIBLE 14
#define ARCHIVE_BUF_MAX 16384

typedef struct archive_state {
    mw_app *app;
    unsigned char *raw;
    int raw_len;
    mw_tar_entry entries[MW_TAR_MAX_ENTRIES];
    int count;
    int selected;
    int scroll;
    char path[MW_PATH_MAX];
    char status[64];
} archive_state;

static mw_app archive_app;
static archive_state archive;

static void archive_set_status(archive_state *state, const char *text)
{
    (void)snprintf(state->status, sizeof(state->status), "%s", text);
}

static bool archive_ensure_buf(archive_state *state)
{
    if (state->raw == NULL) {
        state->raw = (unsigned char *)malloc(ARCHIVE_BUF_MAX);
        if (state->raw == NULL) {
            archive_set_status(state, "Out of memory");
            return false;
        }
    }
    return true;
}

static void archive_load(archive_state *state, const char *path)
{
    char resolved[MW_PATH_MAX];
    int len;
    int count;

    if (!archive_ensure_buf(state))
        return;
    mw_fs_resolve(resolved, (int)sizeof(resolved), path);
    len = mw_fs_readfile(resolved, (char *)state->raw, ARCHIVE_BUF_MAX);
    if (len < 0) {
        state->raw_len = 0;
        state->count = 0;
        archive_set_status(state, "No archive loaded (click Pack CWD)");
        return;
    }
    count = mw_tar_parse(state->raw, (size_t)len, state->entries, MW_TAR_MAX_ENTRIES);
    if (count < 0) {
        state->raw_len = 0;
        state->count = 0;
        archive_set_status(state, "Invalid or corrupt .tar archive");
        return;
    }
    state->raw_len = len;
    state->count = count;
    state->selected = 0;
    state->scroll = 0;
    (void)snprintf(state->path, sizeof(state->path), "%s", resolved);
    (void)snprintf(state->status, sizeof(state->status), "Loaded %d entries (%d bytes)",
                   count, len);
}

static void archive_pack_cwd(archive_state *state)
{
    mw_dir_entry dir_entries[MW_FS_MAX_ENTRIES];
    unsigned char file_buf[4096];
    int dir_count;
    int used = 0;
    int packed = 0;
    int i;
    const char *out_path = "/tmp/reunix-backup.tar";

    if (!archive_ensure_buf(state))
        return;
    dir_count = mw_fs_listdir(mw_fs_cwd(), dir_entries, MW_FS_MAX_ENTRIES);
    if (dir_count <= 0) {
        archive_set_status(state, "Nothing in current directory to pack");
        return;
    }
    for (i = 0; i < dir_count; i++) {
        char full[MW_PATH_MAX];
        int flen;
        int next;

        if (strcmp(dir_entries[i].name, ".") == 0 ||
            strcmp(dir_entries[i].name, "..") == 0)
            continue;
        mw_path_join(full, sizeof(full), mw_fs_cwd(), dir_entries[i].name);
        if (dir_entries[i].is_dir) {
            next = mw_tar_append(state->raw, ARCHIVE_BUF_MAX, (size_t)used,
                                 dir_entries[i].name, 0755, true, NULL, 0);
            if (next > 0) {
                used = next;
                packed++;
            }
            continue;
        }
        flen = mw_fs_readfile(full, (char *)file_buf, sizeof(file_buf));
        if (flen < 0)
            continue;
        next = mw_tar_append(state->raw, ARCHIVE_BUF_MAX, (size_t)used,
                             dir_entries[i].name, 0644, false, file_buf, (size_t)flen);
        if (next < 0)
            break;
        used = next;
        packed++;
    }
    used = mw_tar_finish(state->raw, ARCHIVE_BUF_MAX, (size_t)used);
    if (used < 0 || mw_fs_writefile(out_path, (const char *)state->raw, used) < 0) {
        archive_set_status(state, "Failed to write /tmp/reunix-backup.tar");
        return;
    }
    archive_load(state, out_path);
    (void)snprintf(state->status, sizeof(state->status),
                   "Packed %d items -> %s", packed, out_path);
}

static void archive_extract(archive_state *state)
{
    int extracted = 0;
    int i;

    if (state->count <= 0 || state->raw_len <= 0) {
        archive_set_status(state, "Load or pack an archive first");
        return;
    }
    (void)mw_fs_mkdir("/tmp/extract");
    for (i = 0; i < state->count; i++) {
        const mw_tar_entry *e = &state->entries[i];
        char out[MW_PATH_MAX];
        const char *base = e->name;
        const char *slash = strrchr(base, '/');

        if (slash != NULL && slash[1] != '\0')
            base = slash + 1;
        if (base[0] == '\0' || strcmp(base, ".") == 0 || strcmp(base, "..") == 0)
            continue;
        (void)snprintf(out, sizeof(out), "/tmp/extract/%s", base);
        if (e->is_dir) {
            (void)mw_fs_mkdir(out);
            extracted++;
        } else if (e->data_offset + e->size <= (size_t)state->raw_len) {
            if (mw_fs_writefile(out, (const char *)(state->raw + e->data_offset),
                                (int)e->size) >= 0) {
                extracted++;
            }
        }
    }
    (void)snprintf(state->status, sizeof(state->status),
                   "Extracted %d items to /tmp/extract", extracted);
}

static void archive_draw(archive_state *state)
{
    const mw_theme_palette *th = mw_theme_current();
    GR_WINDOW_ID wid = state->app->wid;
    int row;

    mw_fill_rect(wid, mw_gc, 0, 0, ARCHIVE_WIDTH, ARCHIVE_HEIGHT, th->window_bg);
    mw_fill_rect(wid, mw_gc, 0, 0, ARCHIVE_WIDTH, ARCHIVE_TOOLBAR_H, th->panel);
    mw_draw_button(wid, mw_gc, 8, 4, 86, 24, "Pack CWD", false, true);
    mw_draw_button(wid, mw_gc, 102, 4, 86, 24, "Extract", false, false);
    mw_draw_button(wid, mw_gc, 196, 4, 86, 24, "Open Tar", false, false);
    mw_draw_button(wid, mw_gc, 290, 4, 80, 24, "Refresh", false, false);

    mw_fill_rect(wid, mw_gc, 0, ARCHIVE_TOOLBAR_H, ARCHIVE_WIDTH, 24, th->toolbar_bg);
    mw_draw_text_limited(wid, mw_gc, 8, ARCHIVE_TOOLBAR_H + 4,
                         state->path[0] ? state->path : "(no archive)", 60, th->window_text);

    for (row = 0; row < ARCHIVE_VISIBLE && state->scroll + row < state->count; row++) {
        int idx = state->scroll + row;
        const mw_tar_entry *e = &state->entries[idx];
        int y = ARCHIVE_LIST_TOP + row * ARCHIVE_ROW_H;
        char meta[32];

        if (idx == state->selected)
            mw_fill_rect(wid, mw_gc, 0, y - 2, ARCHIVE_WIDTH, ARCHIVE_ROW_H, th->select);
        mw_draw_text_limited(wid, mw_gc, 10, y, e->name, 42,
                             idx == state->selected ? th->select_text : th->window_text);
        (void)snprintf(meta, sizeof(meta), "%s %6u B", e->is_dir ? "DIR " : "FILE",
                       (unsigned int)e->size);
        mw_draw_text_right(wid, mw_gc, ARCHIVE_WIDTH - 10, y, meta,
                           idx == state->selected ? th->select_text : th->muted);
    }
    if (state->count == 0) {
        mw_draw_text(wid, mw_gc, 12, ARCHIVE_LIST_TOP + 8,
                     "Click 'Pack CWD' to archive current directory or open a .tar in UFiles.",
                     th->muted);
    }

    mw_fill_rect(wid, mw_gc, 0, ARCHIVE_HEIGHT - 22, ARCHIVE_WIDTH, 22, th->panel_hi);
    mw_draw_text_limited(wid, mw_gc, 8, ARCHIVE_HEIGHT - 19, state->status, 62,
                         th->panel_text);
    GrFlush();
}

static void archive_draw_cb(mw_app *app)
{
    archive_draw((archive_state *)app->data);
}

static void archive_event(mw_app *app, GR_EVENT *event)
{
    archive_state *state = (archive_state *)app->data;

    if (event->type == GR_EVENT_TYPE_EXPOSURE && event->exposure.wid == app->wid) {
        archive_draw(state);
    } else if (event->type == GR_EVENT_TYPE_BUTTON_DOWN && event->button.wid == app->wid) {
        int x = event->button.x;
        int y = event->button.y;

        GrSetFocus(app->wid);
        if ((event->button.changebuttons & GR_BUTTON_SCROLLUP) != 0) {
            state->scroll -= 3;
            if (state->scroll < 0)
                state->scroll = 0;
            archive_draw(state);
            return;
        } else if ((event->button.changebuttons & GR_BUTTON_SCROLLDN) != 0) {
            int max_s = state->count > ARCHIVE_VISIBLE ? state->count - ARCHIVE_VISIBLE : 0;
            state->scroll += 3;
            if (state->scroll > max_s)
                state->scroll = max_s;
            archive_draw(state);
            return;
        }
        if (y < ARCHIVE_TOOLBAR_H) {
            if (x >= 8 && x < 94)
                archive_pack_cwd(state);
            else if (x >= 102 && x < 188)
                archive_extract(state);
            else if (x >= 196 && x < 282)
                archive_load(state, "/tmp/reunix-backup.tar");
            else if (x >= 290 && x < 370 && state->path[0] != '\0')
                archive_load(state, state->path);
            archive_draw(state);
        } else if (y >= ARCHIVE_LIST_TOP && y < ARCHIVE_HEIGHT - 22) {
            int row = (y - ARCHIVE_LIST_TOP) / ARCHIVE_ROW_H;
            int idx = state->scroll + row;
            if (idx >= 0 && idx < state->count) {
                state->selected = idx;
                archive_draw(state);
            }
        }
    } else if (event->type == GR_EVENT_TYPE_KEY_DOWN && event->keystroke.wid == app->wid) {
        if (event->keystroke.ch == MWKEY_UP && state->selected > 0) {
            state->selected--;
            if (state->selected < state->scroll)
                state->scroll = state->selected;
            archive_draw(state);
        } else if (event->keystroke.ch == MWKEY_DOWN && state->selected + 1 < state->count) {
            state->selected++;
            if (state->selected >= state->scroll + ARCHIVE_VISIBLE)
                state->scroll = state->selected - ARCHIVE_VISIBLE + 1;
            archive_draw(state);
        } else if (event->keystroke.ch == MWKEY_PAGEUP) {
            state->scroll -= ARCHIVE_VISIBLE;
            if (state->scroll < 0)
                state->scroll = 0;
            archive_draw(state);
        } else if (event->keystroke.ch == MWKEY_PAGEDOWN) {
            int max_s = state->count > ARCHIVE_VISIBLE ? state->count - ARCHIVE_VISIBLE : 0;
            state->scroll += ARCHIVE_VISIBLE;
            if (state->scroll > max_s)
                state->scroll = max_s;
            archive_draw(state);
        }
    }
}

static void archive_open(mw_app *app)
{
    archive_state *state = (archive_state *)app->data;

    app->x = 340;
    app->y = 140;
    if (state->path[0] == '\0')
        archive_load(state, "/tmp/reunix-backup.tar");
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       ARCHIVE_WIDTH, ARCHIVE_HEIGHT, MW_COLOR_WINDOW))
        return;
    archive_draw(state);
}

static void archive_close(mw_app *app)
{
    archive_state *state = (archive_state *)app->data;

    if (state != NULL && state->raw != NULL) {
        free(state->raw);
        state->raw = NULL;
        state->raw_len = 0;
    }
}

void mw_archive_open_path(const char *path)
{
    archive_load(&archive, path);
    if (archive_app.open) {
        mw_app_focus(&archive_app);
        archive_draw(&archive);
    } else {
        mw_app_launch("archive");
    }
}

void mw_archive_register(void)
{
    memset(&archive_app, 0, sizeof(archive_app));
    memset(&archive, 0, sizeof(archive));
    archive.app = &archive_app;
    archive_app.id = "archive";
    archive_app.title = "UArchive";
    archive_app.subtitle = "Create and extract .tar";
    archive_app.open_window = archive_open;
    archive_app.draw = archive_draw_cb;
    archive_app.event = archive_event;
    archive_app.close = archive_close;
    archive_app.data = &archive;
    mw_app_register(&archive_app);
}
