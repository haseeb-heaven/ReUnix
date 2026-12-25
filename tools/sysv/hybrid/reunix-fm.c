/*
 * ReUnix Files - HYBRID ReUnix C11 / Xlib utility driving the original
 * AT&T UNIX System V ls, cp, mv, mkdir, rm, tar, compress and uncompress.
 * Every operation is executed by the real Unix binaries in /usr/bin and
 * /usr/sbin through execv (no shell, no C++).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "reunix-prov.h"
#include "reunix-xui.h"

#define FM_LOG_MAX 32768

struct FmApp {
    struct ReunixUI ui;
    struct ReunixField dir;
    struct ReunixField src;
    struct ReunixField dst;
    char logbuf[FM_LOG_MAX];
    char status[512];
    int focus; /* 0 none, 1 dir, 2 src, 3 dst */
    int quit;
};

static void fm_log_append(struct FmApp *app, const char *text)
{
    size_t cur = strlen(app->logbuf);
    size_t room;
    size_t n;
    if (!text)
        return;
    if (cur + 1 >= FM_LOG_MAX)
        return;
    room = FM_LOG_MAX - 1 - cur;
    n = strlen(text);
    if (n > room)
        n = room;
    memcpy(app->logbuf + cur, text, n);
    app->logbuf[cur + n] = '\0';
}

static void fm_log_line(struct FmApp *app, const char *text)
{
    fm_log_append(app, text);
    fm_log_append(app, "\n");
}

static void fm_run_tool(struct FmApp *app, const char *const argv[],
                        const char *display, const char *status_ok)
{
    static char out[16384];
    int exit_code = -1;
    int i;
    char rcmsg[64];

    fm_log_append(app, "$ ");
    fm_log_line(app, display);
    if (reunix_run(argv, NULL, out, sizeof(out), &exit_code) != 0) {
        fm_log_line(app, "[failed to launch tool]");
        snprintf(app->status, sizeof(app->status),
                 "Failed to launch %s.", argv[0]);
        return;
    }
    if (out[0])
        fm_log_append(app, out);
    if (strlen(out) == 0 || out[strlen(out) - 1] != '\n')
        fm_log_append(app, "\n");
    snprintf(rcmsg, sizeof(rcmsg), "[exit %d]\n", exit_code);
    fm_log_append(app, rcmsg);
    fm_log_append(app, "\n");
    if (exit_code == 0)
        snprintf(app->status, sizeof(app->status), "%s", status_ok);
    else
        snprintf(app->status, sizeof(app->status),
                 "Tool exit code %d from %s.", exit_code, argv[0]);
    (void)i;
}

static void fm_list(struct FmApp *app)
{
    const char *argv[4];
    char disp[600];
    if (!app->dir.value[0]) {
        snprintf(app->status, sizeof(app->status), "Invalid directory name.");
        return;
    }
    argv[0] = REUNIX_LS_PATH;
    argv[1] = "-la";
    argv[2] = app->dir.value;
    argv[3] = 0;
    snprintf(disp, sizeof(disp), "%s -la %s", REUNIX_LS_PATH, app->dir.value);
    fm_run_tool(app, argv, disp,
                "Directory listing produced by original AT&T System V /usr/bin/ls.");
}

static void fm_copy(struct FmApp *app)
{
    const char *argv[5];
    char disp[1100];
    if (!app->src.value[0] || !app->dst.value[0]) {
        snprintf(app->status, sizeof(app->status), "Invalid source or target.");
        return;
    }
    argv[0] = REUNIX_CP_PATH;
    argv[1] = "-p";
    argv[2] = app->src.value;
    argv[3] = app->dst.value;
    argv[4] = 0;
    snprintf(disp, sizeof(disp), "%s -p %s %s", REUNIX_CP_PATH,
             app->src.value, app->dst.value);
    fm_run_tool(app, argv, disp,
                "Copy executed by original AT&T System V /usr/bin/cp.");
}

static void fm_move(struct FmApp *app)
{
    const char *argv[4];
    char disp[1100];
    if (!app->src.value[0] || !app->dst.value[0]) {
        snprintf(app->status, sizeof(app->status), "Invalid source or target.");
        return;
    }
    argv[0] = REUNIX_MV_PATH;
    argv[1] = app->src.value;
    argv[2] = app->dst.value;
    argv[3] = 0;
    snprintf(disp, sizeof(disp), "%s %s %s", REUNIX_MV_PATH,
             app->src.value, app->dst.value);
    fm_run_tool(app, argv, disp,
                "Move executed by original AT&T System V /usr/bin/mv.");
}

static void fm_mkdir(struct FmApp *app)
{
    const char *argv[3];
    char disp[600];
    if (!app->dst.value[0]) {
        snprintf(app->status, sizeof(app->status), "Invalid directory name.");
        return;
    }
    argv[0] = REUNIX_MKDIR_PATH;
    argv[1] = app->dst.value;
    argv[2] = 0;
    snprintf(disp, sizeof(disp), "%s %s", REUNIX_MKDIR_PATH, app->dst.value);
    fm_run_tool(app, argv, disp,
                "Directory created by original AT&T System V /usr/bin/mkdir.");
}

static void fm_delete(struct FmApp *app)
{
    const char *argv[4];
    char disp[600];
    if (!app->src.value[0]) {
        snprintf(app->status, sizeof(app->status), "Invalid file name.");
        return;
    }
    argv[0] = REUNIX_RM_PATH;
    argv[1] = "-f";
    argv[2] = app->src.value;
    argv[3] = 0;
    snprintf(disp, sizeof(disp), "%s -f %s", REUNIX_RM_PATH, app->src.value);
    fm_run_tool(app, argv, disp,
                "Delete executed by original AT&T System V /usr/bin/rm.");
}

static void fm_tar(struct FmApp *app)
{
    const char *argv[5];
    char disp[1100];
    if (!app->src.value[0] || !app->dst.value[0]) {
        snprintf(app->status, sizeof(app->status),
                 "Invalid source or archive name.");
        return;
    }
    argv[0] = REUNIX_TAR_PATH;
    argv[1] = "-cf";
    argv[2] = app->dst.value;
    argv[3] = app->src.value;
    argv[4] = 0;
    snprintf(disp, sizeof(disp), "%s -cf %s %s", REUNIX_TAR_PATH,
             app->dst.value, app->src.value);
    fm_run_tool(app, argv, disp,
                "Archive created by original AT&T System V /usr/sbin/tar.");
}

static void fm_compress(struct FmApp *app)
{
    const char *argv[4];
    char disp[600];
    if (!app->src.value[0]) {
        snprintf(app->status, sizeof(app->status), "Invalid file name.");
        return;
    }
    argv[0] = REUNIX_COMPRESS;
    argv[1] = "-f";
    argv[2] = app->src.value;
    argv[3] = 0;
    snprintf(disp, sizeof(disp), "%s -f %s", REUNIX_COMPRESS, app->src.value);
    fm_run_tool(app, argv, disp,
                "Compression executed by original AT&T System V /usr/bin/compress.");
}

static void fm_uncompress(struct FmApp *app)
{
    const char *argv[4];
    char disp[600];
    if (!app->src.value[0]) {
        snprintf(app->status, sizeof(app->status), "Invalid file name.");
        return;
    }
    argv[0] = REUNIX_UNCOMPRESS;
    argv[1] = "-f";
    argv[2] = app->src.value;
    argv[3] = 0;
    snprintf(disp, sizeof(disp), "%s -f %s", REUNIX_UNCOMPRESS,
             app->src.value);
    fm_run_tool(app, argv, disp,
                "Decompression executed by original AT&T System V /usr/bin/uncompress.");
}

static void fm_buttons_init(struct ReunixButton *b)
{
    int x = 12;
    int y = 142;
    memset(b, 0, sizeof(struct ReunixButton) * 9);
    b[0].x = x; b[0].y = y; b[0].w = 96; b[0].h = 28; b[0].id = 1;
    b[0].label = "Copy (cp)"; x += 100;
    b[1].x = x; b[1].y = y; b[1].w = 96; b[1].h = 28; b[1].id = 2;
    b[1].label = "Move (mv)"; x += 100;
    b[2].x = x; b[2].y = y; b[2].w = 96; b[2].h = 28; b[2].id = 3;
    b[2].label = "Mkdir"; x += 100;
    b[3].x = x; b[3].y = y; b[3].w = 96; b[3].h = 28; b[3].id = 4;
    b[3].label = "Delete (rm)"; x += 100;
    b[4].x = x; b[4].y = y; b[4].w = 96; b[4].h = 28; b[4].id = 5;
    b[4].label = "Tar (tar)"; x += 100;
    b[5].x = x; b[5].y = y; b[5].w = 96; b[5].h = 28; b[5].id = 6;
    b[5].label = "Compress"; x += 100;
    b[6].x = x; b[6].y = y; b[6].w = 96; b[6].h = 28; b[6].id = 7;
    b[6].label = "Uncompress"; x += 100;
    b[7].x = x; b[7].y = y; b[7].w = 96; b[7].h = 28; b[7].id = 8;
    b[7].label = "About / Help";
    b[8].x = 618; b[8].y = 38; b[8].w = 100; b[8].h = 26; b[8].id = 9;
    b[8].label = "List (ls)";
}

static void fm_render(struct FmApp *app)
{
    struct ReunixUI *ui = &app->ui;
    struct ReunixButton b[9];
    int line_h = rui_font_h(ui);

    rui_fill(ui, 0, 0, ui->width, ui->height, ui->bg);
    rui_text_at(ui, 12, 8,
                "[HYBRID] ReUnix C11 Xlib front-end driving the original AT&T System V ls, cp, mv, mkdir, rm, tar, compress",
                ui->accent);
    rui_text_at(ui, 12, 38, "Directory:", ui->fg);
    app->dir.x = 88; app->dir.y = 38; app->dir.w = 520; app->dir.h = 26;
    rui_field_draw(ui, &app->dir);
    rui_text_at(ui, 12, 72, "Source:", ui->fg);
    app->src.x = 88; app->src.y = 72; app->src.w = 520; app->src.h = 26;
    rui_field_draw(ui, &app->src);
    rui_text_at(ui, 12, 104, "Target:", ui->fg);
    app->dst.x = 88; app->dst.y = 104; app->dst.w = 520; app->dst.h = 26;
    rui_field_draw(ui, &app->dst);

    fm_buttons_init(b);
    {
        int i;
        for (i = 0; i < 9; i++)
            rui_button_draw(ui, &b[i]);
    }
    app->dir.active = (app->focus == 1);
    app->src.active = (app->focus == 2);
    app->dst.active = (app->focus == 3);
    rui_field_draw(ui, &app->dir);
    rui_field_draw(ui, &app->src);
    rui_field_draw(ui, &app->dst);
    rui_text_at(ui, 12, 180, app->status, ui->fg);
    rui_box(ui, 12, 210, 816, 420, ui->bg, ui->fg);
    rui_draw_log(ui, 12, 210, 816, 420, app->logbuf, line_h + 2);
    XFlush(ui->dpy);
}

static void fm_handle_button(struct FmApp *app, int id)
{
    if (id == 1)
        fm_copy(app);
    else if (id == 2)
        fm_move(app);
    else if (id == 3)
        fm_mkdir(app);
    else if (id == 4)
        fm_delete(app);
    else if (id == 5)
        fm_tar(app);
    else if (id == 6)
        fm_compress(app);
    else if (id == 7)
        fm_uncompress(app);
    else if (id == 8) {
        fm_log_append(app, "--- ");
        fm_log_append(app, REUNIX_FM_ABOUT);
        fm_log_append(app, "\n");
        snprintf(app->status, sizeof(app->status),
                 "About: HYBRID ReUnix C11 Xlib front-end + AT&T System V file tools.");
    } else if (id == 9) {
        fm_list(app);
    }
}

static void fm_handle_button_press(struct FmApp *app, int bx, int by)
{
    struct ReunixButton b[9];
    int bid;
    struct ReunixField *fields[3];
    int i;
    int hit;

    fm_buttons_init(b);
    bid = rui_button_hit(b, 9, bx, by);
    if (bid > 0) {
        fm_handle_button(app, bid);
        return;
    }
    fields[0] = &app->dir;
    fields[1] = &app->src;
    fields[2] = &app->dst;
    hit = -1;
    for (i = 0; i < 3; i++) {
        if (bx >= fields[i]->x && bx < fields[i]->x + fields[i]->w &&
            by >= fields[i]->y && by < fields[i]->y + fields[i]->h) {
            hit = i;
            break;
        }
    }
    if (hit >= 0) {
        app->focus = hit + 1;
        fields[hit]->active = 1;
    } else {
        app->focus = 0;
    }
    for (i = 0; i < 3; i++) {
        fields[i]->active = (app->focus == i + 1);
    }
}

static void fm_handle_key(struct FmApp *app, XKeyEvent *kev)
{
    char buf[16];
    KeySym ks;
    int len;
    struct ReunixField *f = NULL;

    len = XLookupString(kev, buf, sizeof(buf) - 1, &ks, NULL);
    buf[len] = '\0';
    if (app->focus == 1)
        f = &app->dir;
    else if (app->focus == 2)
        f = &app->src;
    else if (app->focus == 3)
        f = &app->dst;
    if (f)
        rui_field_key(f, ks, buf, len);
}

int main(int argc, char **argv)
{
    struct FmApp app;
    const char *dir = "/work/reunix";
    int i;

    memset(&app, 0, sizeof(app));
    for (i = 1; i < argc; i++) {
        if (argv[i][0] != '-')
            dir = argv[i];
    }
    if (rui_init(&app.ui, REUNIX_FM_TITLE, 840, 640) != 0) {
        fprintf(stderr, "reunix-fm: cannot open X display\n");
        return 1;
    }
    rui_field_init(&app.dir, 88, 38, 520, 26, dir);
    rui_field_init(&app.src, 88, 72, 520, 26, "");
    rui_field_init(&app.dst, 88, 104, 520, 26, "");
    app.logbuf[0] = '\0';
    snprintf(app.status, sizeof(app.status), "Ready.");
    app.focus = 0;
    rui_map(&app.ui);
    fm_list(&app);
    fm_render(&app);

    while (!app.quit) {
        XEvent ev;
        XNextEvent(app.ui.dpy, &ev);
        if (rui_is_close(&app.ui, &ev)) {
            app.quit = 1;
        } else if (ev.type == Expose) {
            fm_render(&app);
        } else if (ev.type == ButtonPress) {
            fm_handle_button_press(&app, ev.xbutton.x, ev.xbutton.y);
            fm_render(&app);
        } else if (ev.type == KeyPress) {
            fm_handle_key(&app, &ev.xkey);
            fm_render(&app);
        }
    }
    rui_close(&app.ui);
    return 0;
}
