/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "umate/umate_app.h"
#include "umate/umate_fs.h"
#include "umate/umate_theme.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ED_BUF_MAX 4096

typedef struct ed_state {
    char path[UMATE_PATH_MAX];
    char text[ED_BUF_MAX];
    int len;
    char status[64];
} ed_state;

static umate_app ed_app;
static ed_state *ed_data;

static void ed_load_file(const char *path)
{
    int n;

    if (ed_data == NULL || path == NULL)
        return;
    (void)snprintf(ed_data->path, sizeof(ed_data->path), "%s", path);
    n = umate_fs_readfile(path, ed_data->text, ED_BUF_MAX - 1);
    if (n >= 0) {
        ed_data->len = n;
        ed_data->text[n] = '\0';
        (void)snprintf(ed_data->status, sizeof(ed_data->status), "Loaded %d bytes", n);
    } else {
        ed_data->len = 0;
        ed_data->text[0] = '\0';
        (void)snprintf(ed_data->status, sizeof(ed_data->status), "New file: %s", path);
    }
}

static void ed_save(void)
{
    int w;

    if (ed_data == NULL)
        return;
    w = umate_fs_writefile(ed_data->path, ed_data->text, ed_data->len);
    if (w >= 0)
        (void)snprintf(ed_data->status, sizeof(ed_data->status), "Saved %d bytes", w);
    else
        (void)snprintf(ed_data->status, sizeof(ed_data->status), "Save failed (permissions?)");
}

static void ed_draw(umate_app *app, umate_canvas *cv, int x, int y, int w, int h)
{
    const umate_theme *th = umate_theme_current();
    int i = 0;
    int line = 0;
    int vis = (h - 62) / 17;

    (void)app;
    if (ed_data == NULL)
        return;
    umate_fill_rect(cv, x, y, w, h, th->window_bg);
    umate_fill_rect(cv, x, y, w, 32, th->panel);
    umate_draw_button(cv, x + 8, y + 4, 68, 24, "Save", false, true);
    umate_draw_button(cv, x + 84, y + 4, 80, 24, "Reload", false, false);
    umate_draw_text_limited(cv, x + 176, y + 8, ed_data->path, (w - 186) / 8, th->panel_text);

    while (i <= ed_data->len && line < vis) {
        char buf[80];
        char ln[8];
        int k = 0;

        while (i < ed_data->len && ed_data->text[i] != '\n' && k < 72)
            buf[k++] = ed_data->text[i++];
        while (i < ed_data->len && ed_data->text[i] != '\n')
            i++;
        if (i < ed_data->len && ed_data->text[i] == '\n')
            i++;
        buf[k] = '\0';
        (void)snprintf(ln, sizeof(ln), "%3d", line + 1);
        umate_draw_text(cv, x + 6, y + 38 + line * 17, ln, th->muted);
        umate_draw_text_limited(cv, x + 38, y + 38 + line * 17, buf, (w - 46) / 8,
                                th->window_text);
        line++;
    }

    umate_fill_rect(cv, x, y + h - 22, w, 22, th->panel_hi);
    umate_draw_text_limited(cv, x + 10, y + h - 19, ed_data->status, (w - 20) / 8,
                            th->panel_text);
}

static void ed_click(umate_app *app, int rx, int ry, int btn, bool dbl)
{
    (void)app;
    (void)btn;
    (void)dbl;
    if (ed_data == NULL || ry >= 32)
        return;
    if (rx >= 8 && rx < 76)
        ed_save();
    else if (rx >= 84 && rx < 164)
        ed_load_file(ed_data->path);
}

static void ed_key(umate_app *app, uint16_t key, char ascii, uint8_t mods)
{
    (void)app;
    (void)mods;
    if (ed_data == NULL)
        return;
    if (ascii == '\b' || key == 0x0eU) {
        if (ed_data->len > 0)
            ed_data->text[--ed_data->len] = '\0';
    } else if (ascii == '\r' || ascii == '\n') {
        if (ed_data->len + 1 < ED_BUF_MAX) {
            ed_data->text[ed_data->len++] = '\n';
            ed_data->text[ed_data->len] = '\0';
        }
    } else if (ascii >= 32 && ascii < 127) {
        if (ed_data->len + 1 < ED_BUF_MAX) {
            ed_data->text[ed_data->len++] = ascii;
            ed_data->text[ed_data->len] = '\0';
        }
    }
}

static void ed_open(umate_app *app)
{
    (void)app;
    if (ed_data == NULL) {
        ed_data = (ed_state *)calloc(1, sizeof(*ed_data));
        if (ed_data == NULL)
            return;
        ed_load_file("/etc/motd");
    }
}

static void ed_close(umate_app *app)
{
    (void)app;
    free(ed_data);
    ed_data = NULL;
}

void umate_editor_open_path(const char *path)
{
    umate_app_launch("editor");
    ed_load_file(path);
}

void umate_editor_register(void)
{
    memset(&ed_app, 0, sizeof(ed_app));
    ed_app.id = "editor";
    ed_app.title = "UEditor";
    ed_app.subtitle = "Pluma-style text editor";
    ed_app.cat = UMATE_CAT_ACCESSORIES;
    ed_app.def_w = 580;
    ed_app.def_h = 380;
    ed_app.open_cb = ed_open;
    ed_app.draw_cb = ed_draw;
    ed_app.click_cb = ed_click;
    ed_app.key_cb = ed_key;
    ed_app.close_cb = ed_close;
    umate_app_register(&ed_app);
}
