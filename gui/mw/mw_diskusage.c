/* ReUnix project code; not part of original Research Unix V7.
 *
 * UDiskUsage: Real AT&T Unix filesystem & directory usage analyzer using
 * umon_storage_update() kernel telemetry and mw_fs_listdir() directory counts.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mw/mw_fs.h"
#include "mw/mw_theme.h"
#include "mw/mw_ui.h"
#include "storage.h"

#define DU_WIDTH 620
#define DU_HEIGHT 420

typedef struct du_dir_stat {
    const char *path;
    int entries;
    uint32_t bytes;
} du_dir_stat;

typedef struct du_state {
    umon_storage_state storage;
    du_dir_stat dirs[5];
} du_state;

static mw_app du_app;
static du_state *du_data;
static char du_status[64] = "Real V7 mount & directory scan";

static const char *const scan_dirs[5] = {
    "/bin", "/usr/bin", "/etc", "/tmp", "/home"
};

static void du_refresh(void)
{
    mw_dir_entry list[MW_FS_MAX_ENTRIES];
    int i;
    int j;

    if (du_data == NULL)
        return;
    umon_storage_init(&du_data->storage);
    (void)umon_storage_update(&du_data->storage, 1000U);
    for (i = 0; i < 5; i++) {
        int cnt = mw_fs_listdir(scan_dirs[i], list, MW_FS_MAX_ENTRIES);
        uint32_t sum = 0U;
        int real_cnt = 0;

        for (j = 0; j < cnt; j++) {
            if (strcmp(list[j].name, ".") == 0 || strcmp(list[j].name, "..") == 0)
                continue;
            real_cnt++;
            sum += list[j].size;
        }
        du_data->dirs[i].path = scan_dirs[i];
        du_data->dirs[i].entries = cnt >= 0 ? real_cnt : -1;
        du_data->dirs[i].bytes = sum;
    }
    (void)snprintf(du_status, sizeof(du_status), "Scanned %d mounts and 5 root trees",
                   du_data->storage.fs_count);
}

static void du_draw(mw_app *app)
{
    const mw_theme_palette *th = mw_theme_current();
    GR_WINDOW_ID wid = app->wid;
    char buf[80];
    int i;

    if (du_data == NULL)
        return;
    mw_fill_rect(wid, mw_gc, 0, 0, DU_WIDTH, DU_HEIGHT, th->window_bg);
    mw_fill_rect(wid, mw_gc, 0, 0, DU_WIDTH, 36, th->panel);
    mw_fill_rect(wid, mw_gc, 0, 34, DU_WIDTH, 2, th->accent);
    mw_draw_text(wid, mw_gc, 14, 10, "UDiskUsage  (AT&T Unix Storage Analyzer)",
                 th->panel_text);
    mw_draw_button(wid, mw_gc, DU_WIDTH - 96, 5, 84, 24, "Refresh", false, true);

    mw_draw_text(wid, mw_gc, 14, 48, "Mounted Filesystems:", th->window_text);
    for (i = 0; i < du_data->storage.fs_count && i < 4; i++) {
        const umon_fs_info *fs = &du_data->storage.filesystems[i];
        int y = 70 + i * 38;
        int bar_w = DU_WIDTH - 36;
        int fill_w = (bar_w * (int)(fs->used_pct > 100U ? 100U : fs->used_pct)) / 100;

        (void)snprintf(buf, sizeof(buf), "%s on %s  (%u / %u KiB, %u%% used, free %u KiB)",
                       fs->device, fs->mount_point, fs->used_kib, fs->total_kib,
                       (unsigned int)fs->used_pct, fs->free_kib);
        mw_draw_text_limited(wid, mw_gc, 16, y, buf, 72, th->window_text);
        mw_fill_rect(wid, mw_gc, 16, y + 18, bar_w, 12, th->panel);
        if (fill_w > 0)
            mw_fill_rect(wid, mw_gc, 16, y + 18, fill_w, 12,
                         fs->used_pct > 85U ? MW_COLOR_DANGER : th->accent);
        mw_frame_rect(wid, mw_gc, 16, y + 18, bar_w, 12, th->card_border);
    }

    mw_draw_text(wid, mw_gc, 14, 232, "Top Directory Breakdown:", th->window_text);
    for (i = 0; i < 5; i++) {
        int y = 254 + i * 26;
        const du_dir_stat *ds = &du_data->dirs[i];

        mw_fill_rect(wid, mw_gc, 14, y, DU_WIDTH - 28, 22, th->card);
        mw_frame_rect(wid, mw_gc, 14, y, DU_WIDTH - 28, 22, th->card_border);
        if (ds->entries >= 0) {
            (void)snprintf(buf, sizeof(buf), "%-12s  %3d items   %7u KiB",
                           ds->path, ds->entries, (ds->bytes + 1023U) / 1024U);
        } else {
            (void)snprintf(buf, sizeof(buf), "%-12s  (unreadable)", ds->path);
        }
        mw_draw_text_limited(wid, mw_gc, 24, y + 3, buf, 70, th->panel_text);
    }

    mw_fill_rect(wid, mw_gc, 0, DU_HEIGHT - 22, DU_WIDTH, 22, th->panel_hi);
    mw_draw_text_limited(wid, mw_gc, 10, DU_HEIGHT - 19, du_status, 74, th->panel_text);
    GrFlush();
}

static void du_event(mw_app *app, GR_EVENT *event)
{
    if (event->type == GR_EVENT_TYPE_EXPOSURE && event->exposure.wid == app->wid) {
        du_draw(app);
    } else if (event->type == GR_EVENT_TYPE_BUTTON_DOWN && event->button.wid == app->wid) {
        GrSetFocus(app->wid);
        if (event->button.y < 34 && event->button.x >= DU_WIDTH - 96) {
            du_refresh();
            du_draw(app);
        }
    }
}

static void du_open(mw_app *app)
{
    app->x = 300;
    app->y = 120;
    if (du_data == NULL) {
        du_data = (du_state *)calloc(1, sizeof(*du_data));
        if (du_data == NULL)
            return;
    }
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       DU_WIDTH, DU_HEIGHT, MW_COLOR_WINDOW))
        return;
    du_refresh();
    du_draw(app);
}

static void du_close(mw_app *app)
{
    (void)app;
    if (du_data != NULL) {
        free(du_data);
        du_data = NULL;
    }
}

void mw_diskusage_register(void)
{
    memset(&du_app, 0, sizeof(du_app));
    du_app.id = "diskusage";
    du_app.title = "UDiskUsage";
    du_app.subtitle = "Storage & directory analyzer";
    du_app.open_window = du_open;
    du_app.draw = du_draw;
    du_app.event = du_event;
    du_app.close = du_close;
    mw_app_register(&du_app);
}
