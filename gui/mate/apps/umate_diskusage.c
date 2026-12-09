/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "umate/umate_app.h"
#include "umate/umate_fs.h"
#include "umate/umate_theme.h"
#include "storage.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct du_state {
    umon_storage_state storage;
    int entries[5];
    uint32_t bytes[5];
} du_state;

static umate_app du_app;
static du_state *du_data;
static const char *const du_dirs[5] = { "/bin", "/usr/bin", "/etc", "/tmp", "/home" };

static void du_refresh(void)
{
    umate_dir_entry list[UMATE_FS_MAX_ENTRIES];
    int i;
    int j;

    if (du_data == NULL)
        return;
    umon_storage_init(&du_data->storage);
    (void)umon_storage_update(&du_data->storage, 1000U);
    for (i = 0; i < 5; i++) {
        int n = umate_fs_listdir(du_dirs[i], list, UMATE_FS_MAX_ENTRIES);
        uint32_t sum = 0U;
        int real_n = 0;
        for (j = 0; j < n; j++) {
            if (strcmp(list[j].name, ".") == 0 || strcmp(list[j].name, "..") == 0)
                continue;
            real_n++;
            sum += list[j].size;
        }
        du_data->entries[i] = n >= 0 ? real_n : -1;
        du_data->bytes[i] = sum;
    }
}

static void du_draw(umate_app *app, umate_canvas *cv, int x, int y, int w, int h)
{
    const umate_theme *th = umate_theme_current();
    char buf[72];
    int i;

    (void)app;
    if (du_data == NULL)
        return;
    umate_fill_rect(cv, x, y, w, h, th->window_bg);
    umate_fill_rect(cv, x, y, w, 34, th->panel);
    umate_draw_text(cv, x + 12, y + 9, "UDiskUsage (AT&T Unix Storage)", th->panel_text);
    umate_draw_button(cv, x + w - 90, y + 5, 80, 24, "Refresh", false, true);

    for (i = 0; i < du_data->storage.fs_count && i < 3; i++) {
        const umon_fs_info *fs = &du_data->storage.filesystems[i];
        int ry = y + 46 + i * 38;
        int bw = w - 28;
        int fw = (bw * (int)(fs->used_pct > 100U ? 100U : fs->used_pct)) / 100;
        (void)snprintf(buf, sizeof(buf), "%s on %s (%u/%u KiB, %u%%)",
                       fs->device, fs->mount_point, fs->used_kib, fs->total_kib,
                       (unsigned int)fs->used_pct);
        umate_draw_text_limited(cv, x + 14, ry, buf, (w - 28) / 8, th->window_text);
        umate_fill_rect(cv, x + 14, ry + 18, bw, 12, th->panel);
        if (fw > 0)
            umate_fill_rect(cv, x + 14, ry + 18, fw, 12, th->accent);
        umate_frame_rect(cv, x + 14, ry + 18, bw, 12, th->border);
    }

    umate_draw_text(cv, x + 14, y + 170, "Directory Usage:", th->window_text);
    for (i = 0; i < 5; i++) {
        int ry = y + 194 + i * 26;
        umate_fill_rect(cv, x + 14, ry, w - 28, 22, th->card);
        umate_frame_rect(cv, x + 14, ry, w - 28, 22, th->border);
        if (du_data->entries[i] >= 0) {
            (void)snprintf(buf, sizeof(buf), "%-10s  %3d items  %6u KiB",
                           du_dirs[i], du_data->entries[i],
                           (du_data->bytes[i] + 1023U) / 1024U);
        } else {
            (void)snprintf(buf, sizeof(buf), "%-10s  (unreadable)", du_dirs[i]);
        }
        umate_draw_text_limited(cv, x + 22, ry + 3, buf, (w - 40) / 8, th->window_text);
    }
}

static void du_click(umate_app *app, int rx, int ry, int btn, bool dbl)
{
    (void)btn;
    (void)dbl;
    if (ry < 34 && rx >= app->def_w - 90)
        du_refresh();
}

static void du_open(umate_app *app)
{
    (void)app;
    if (du_data == NULL)
        du_data = (du_state *)calloc(1, sizeof(*du_data));
    du_refresh();
}

static void du_close(umate_app *app)
{
    (void)app;
    free(du_data);
    du_data = NULL;
}

void umate_diskusage_register(void)
{
    memset(&du_app, 0, sizeof(du_app));
    du_app.id = "diskusage";
    du_app.title = "UDiskUsage";
    du_app.subtitle = "Storage & dir analyzer";
    du_app.cat = UMATE_CAT_SYSTEM;
    du_app.def_w = 560;
    du_app.def_h = 360;
    du_app.open_cb = du_open;
    du_app.draw_cb = du_draw;
    du_app.click_cb = du_click;
    du_app.close_cb = du_close;
    umate_app_register(&du_app);
}
