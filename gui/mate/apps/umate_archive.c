/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "umate/umate_app.h"
#include "umate/umate_fs.h"
#include "umate/umate_theme.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAR_BUF_MAX 16384
#define TAR_MAX_ENTS 32

typedef struct tar_entry_info {
    char name[64];
    uint32_t size;
    uint32_t data_off;
    bool is_dir;
} tar_entry_info;

typedef struct arc_state {
    char path[UMATE_PATH_MAX];
    unsigned char raw[TAR_BUF_MAX];
    int raw_len;
    tar_entry_info ents[TAR_MAX_ENTS];
    int count;
    int selected;
    char status[64];
} arc_state;

static umate_app arc_app;
static arc_state *arc_data;

static uint32_t parse_octal(const unsigned char *p, int len)
{
    uint32_t v = 0U;
    int i;
    for (i = 0; i < len && p[i] != '\0' && p[i] != ' '; i++) {
        if (p[i] >= '0' && p[i] <= '7')
            v = (v << 3) | (uint32_t)(p[i] - '0');
    }
    return v;
}

static void arc_parse(void)
{
    int off = 0;

    if (arc_data == NULL)
        return;
    arc_data->count = 0;
    while (off + 512 <= arc_data->raw_len && arc_data->count < TAR_MAX_ENTS) {
        const unsigned char *hdr = arc_data->raw + off;
        tar_entry_info *e;
        uint32_t sz;
        int blocks;

        if (hdr[0] == '\0')
            break;
        e = &arc_data->ents[arc_data->count++];
        (void)snprintf(e->name, sizeof(e->name), "%.*s", 63, (const char *)hdr);
        sz = parse_octal(hdr + 124, 12);
        e->size = sz;
        e->is_dir = (hdr[156] == '5');
        e->data_off = (uint32_t)(off + 512);
        blocks = (int)((sz + 511U) / 512U);
        off += 512 + blocks * 512;
    }
}

static void arc_load(const char *path)
{
    int len;

    if (arc_data == NULL || path == NULL)
        return;
    (void)snprintf(arc_data->path, sizeof(arc_data->path), "%s", path);
    len = umate_fs_readfile(path, (char *)arc_data->raw, TAR_BUF_MAX);
    if (len < 0) {
        arc_data->raw_len = 0;
        arc_data->count = 0;
        (void)snprintf(arc_data->status, sizeof(arc_data->status), "No .tar loaded (click Pack /etc)");
        return;
    }
    arc_data->raw_len = len;
    arc_parse();
    (void)snprintf(arc_data->status, sizeof(arc_data->status), "Loaded %d entries (%d B)",
                   arc_data->count, len);
}

static void arc_pack_cwd(void)
{
    umate_dir_entry list[16];
    int n = umate_fs_listdir(umate_fs_cwd(), list, 16);
    int used = 0;
    int packed = 0;
    int i;

    if (arc_data == NULL || n <= 0)
        return;
    memset(arc_data->raw, 0, TAR_BUF_MAX);
    for (i = 0; i < n && used + 1024 <= TAR_BUF_MAX; i++) {
        char full[UMATE_PATH_MAX];
        unsigned char *hdr = arc_data->raw + used;
        int flen = 0;
        int blocks;
        unsigned int sum = 0U;
        int b;

        if (strcmp(list[i].name, ".") == 0 || strcmp(list[i].name, "..") == 0 || list[i].is_dir)
            continue;
        umate_fs_join(full, (int)sizeof(full), umate_fs_cwd(), list[i].name);
        flen = umate_fs_readfile(full, (char *)(hdr + 512), TAR_BUF_MAX - used - 512);
        if (flen < 0)
            continue;
        (void)snprintf((char *)hdr, 100, "%s", list[i].name);
        (void)snprintf((char *)(hdr + 100), 8, "%07o", 0644);
        (void)snprintf((char *)(hdr + 124), 12, "%011o", (unsigned int)flen);
        hdr[156] = '0';
        memcpy(hdr + 257, "ustar ", 6);
        memset(hdr + 148, ' ', 8);
        for (b = 0; b < 512; b++)
            sum += hdr[b];
        (void)snprintf((char *)(hdr + 148), 8, "%06o ", sum);
        blocks = (flen + 511) / 512;
        used += 512 + blocks * 512;
        packed++;
    }
    if (used + 1024 <= TAR_BUF_MAX)
        used += 1024;
    if (umate_fs_writefile("/tmp/reunix-backup.tar", (const char *)arc_data->raw, used) >= 0) {
        arc_load("/tmp/reunix-backup.tar");
        (void)snprintf(arc_data->status, sizeof(arc_data->status),
                       "Packed %d files -> /tmp/reunix-backup.tar", packed);
    }
}

static void arc_extract(void)
{
    int i;
    int ext = 0;

    if (arc_data == NULL || arc_data->count <= 0)
        return;
    (void)umate_fs_mkdir("/tmp/extract");
    for (i = 0; i < arc_data->count; i++) {
        const tar_entry_info *e = &arc_data->ents[i];
        char out[UMATE_PATH_MAX];
        if (e->is_dir || e->data_off + e->size > (uint32_t)arc_data->raw_len)
            continue;
        (void)snprintf(out, sizeof(out), "/tmp/extract/%s", e->name);
        if (umate_fs_writefile(out, (const char *)(arc_data->raw + e->data_off),
                               (int)e->size) >= 0) {
            ext++;
        }
    }
    (void)snprintf(arc_data->status, sizeof(arc_data->status),
                   "Extracted %d files -> /tmp/extract", ext);
}

static void arc_draw(umate_app *app, umate_canvas *cv, int x, int y, int w, int h)
{
    const umate_theme *th = umate_theme_current();
    char line[72];
    int i;

    (void)app;
    if (arc_data == NULL)
        return;
    umate_fill_rect(cv, x, y, w, h, th->window_bg);
    umate_fill_rect(cv, x, y, w, 34, th->panel);
    umate_draw_button(cv, x + 8, y + 5, 92, 24, "Pack CWD", false, true);
    umate_draw_button(cv, x + 108, y + 5, 86, 24, "Extract", false, false);
    umate_draw_button(cv, x + 202, y + 5, 92, 24, "Open Tar", false, false);

    umate_fill_rect(cv, x, y + 34, w, 22, th->card);
    umate_draw_text_limited(cv, x + 10, y + 37, arc_data->path, (w - 20) / 8, th->window_text);

    for (i = 0; i < 12 && i < arc_data->count; i++) {
        const tar_entry_info *e = &arc_data->ents[i];
        int ry = y + 64 + i * 20;
        if (i == arc_data->selected)
            umate_fill_rect(cv, x + 6, ry, w - 12, 18, th->select);
        (void)snprintf(line, sizeof(line), "%-32s  %6u B", e->name, e->size);
        umate_draw_text_limited(cv, x + 12, ry + 1, line, (w - 24) / 8,
                                i == arc_data->selected ? th->select_text : th->window_text);
    }

    umate_fill_rect(cv, x, y + h - 22, w, 22, th->panel_hi);
    umate_draw_text_limited(cv, x + 10, y + h - 19, arc_data->status, (w - 20) / 8, th->panel_text);
}

static void arc_click(umate_app *app, int rx, int ry, int btn, bool dbl)
{
    (void)app;
    (void)btn;
    (void)dbl;
    if (arc_data == NULL)
        return;
    if (ry < 34) {
        if (rx >= 8 && rx < 100)
            arc_pack_cwd();
        else if (rx >= 108 && rx < 194)
            arc_extract();
        else if (rx >= 202 && rx < 294)
            arc_load("/tmp/reunix-backup.tar");
    } else if (ry >= 64) {
        int idx = (ry - 64) / 20;
        if (idx >= 0 && idx < arc_data->count)
            arc_data->selected = idx;
    }
}

static void arc_open(umate_app *app)
{
    (void)app;
    if (arc_data == NULL) {
        arc_data = (arc_state *)calloc(1, sizeof(*arc_data));
        if (arc_data != NULL)
            arc_load("/tmp/reunix-backup.tar");
    }
}

static void arc_close(umate_app *app)
{
    (void)app;
    free(arc_data);
    arc_data = NULL;
}

void umate_archive_open_path(const char *path)
{
    umate_app_launch("archive");
    arc_load(path);
}

void umate_archive_register(void)
{
    memset(&arc_app, 0, sizeof(arc_app));
    arc_app.id = "archive";
    arc_app.title = "UArchive";
    arc_app.subtitle = ".tar archive manager";
    arc_app.cat = UMATE_CAT_ACCESSORIES;
    arc_app.def_w = 500;
    arc_app.def_h = 340;
    arc_app.open_cb = arc_open;
    arc_app.draw_cb = arc_draw;
    arc_app.click_cb = arc_click;
    arc_app.close_cb = arc_close;
    umate_app_register(&arc_app);
}
