/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "umate/umate_app.h"
#include "umate/umate_fs.h"
#include "umate/umate_theme.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VIEW_MAX 8192

typedef struct viewer_state {
    char path[UMATE_PATH_MAX];
    char buf[VIEW_MAX];
    int len;
} viewer_state;

static umate_app viewer_app;
static viewer_state *vw_data;

static void vw_load(const char *path)
{
    int n;

    if (vw_data == NULL || path == NULL)
        return;
    (void)snprintf(vw_data->path, sizeof(vw_data->path), "%s", path);
    n = umate_fs_readfile(path, vw_data->buf, VIEW_MAX - 1);
    vw_data->len = n > 0 ? n : 0;
    vw_data->buf[vw_data->len] = '\0';
}

static void vw_draw(umate_app *app, umate_canvas *cv, int x, int y, int w, int h)
{
    const umate_theme *th = umate_theme_current();
    int i = 0;
    int row = 0;
    char msg[72];

    (void)app;
    if (vw_data == NULL)
        return;
    umate_fill_rect(cv, x, y, w, h, th->window_bg);
    umate_fill_rect(cv, x, y, w, 34, th->panel);
    umate_draw_button(cv, x + 8, y + 5, 90, 24, "/etc/motd", false, false);
    umate_draw_button(cv, x + 106, y + 5, 118, 24, "screenshot.ppm", false, true);
    umate_draw_text_limited(cv, x + 234, y + 9, vw_data->path, (w - 244) / 8, th->panel_text);

    if (vw_data->len == 0) {
        umate_draw_text(cv, x + 16, y + 52, "Open a .ppm image or text document.", th->muted);
    } else if (strncmp(vw_data->buf, "P6\n", 3) == 0 || strncmp(vw_data->buf, "P3\n", 3) == 0) {
        (void)snprintf(msg, sizeof(msg), "PPM Image (%d bytes): %s", vw_data->len, vw_data->path);
        umate_draw_text(cv, x + 16, y + 50, msg, th->window_text);
        umate_fill_rect(cv, x + 16, y + 76, w - 32, h - 94, th->card);
        umate_frame_rect(cv, x + 16, y + 76, w - 32, h - 94, th->accent);
    } else {
        while (i <= vw_data->len && row < (h - 56) / 17) {
            char line[64];
            int k = 0;
            while (i < vw_data->len && vw_data->buf[i] != '\n' && k < 60)
                line[k++] = vw_data->buf[i++];
            while (i < vw_data->len && vw_data->buf[i] != '\n')
                i++;
            if (i < vw_data->len && vw_data->buf[i] == '\n')
                i++;
            line[k] = '\0';
            umate_draw_text_limited(cv, x + 14, y + 44 + row * 17, line, (w - 28) / 8,
                                    th->window_text);
            row++;
        }
    }
}

static void vw_click(umate_app *app, int rx, int ry, int btn, bool dbl)
{
    (void)app;
    (void)btn;
    (void)dbl;
    if (ry >= 34)
        return;
    if (rx >= 8 && rx < 98)
        vw_load("/etc/motd");
    else if (rx >= 106 && rx < 224)
        vw_load("/tmp/screenshot.ppm");
}

static void vw_open(umate_app *app)
{
    (void)app;
    if (vw_data == NULL) {
        vw_data = (viewer_state *)calloc(1, sizeof(*vw_data));
        if (vw_data != NULL)
            vw_load("/etc/motd");
    }
}

static void vw_close(umate_app *app)
{
    (void)app;
    free(vw_data);
    vw_data = NULL;
}

void umate_viewer_open_path(const char *path)
{
    umate_app_launch("viewer");
    vw_load(path);
}

void umate_viewer_register(void)
{
    memset(&viewer_app, 0, sizeof(viewer_app));
    viewer_app.id = "viewer";
    viewer_app.title = "UViewer";
    viewer_app.subtitle = "Image & doc viewer";
    viewer_app.cat = UMATE_CAT_GRAPHICS;
    viewer_app.def_w = 540;
    viewer_app.def_h = 340;
    viewer_app.open_cb = vw_open;
    viewer_app.draw_cb = vw_draw;
    viewer_app.click_cb = vw_click;
    viewer_app.close_cb = vw_close;
    umate_app_register(&viewer_app);
}
