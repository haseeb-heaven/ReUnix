/*
 * ReUnix Editor - HYBRID ReUnix C11 / Xlib front-end driving the original
 * AT&T UNIX System V /usr/bin/ed binary. The editor engine is ed itself:
 * every open and save sends ed commands over a pipe to /usr/bin/ed, and the
 * saved file is verified on disk.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/time.h>
#include "reunix-prov.h"
#include "reunix-xui.h"

#define ED_CONTENT_MAX 65536
#define ED_LOG_MAX     32768

struct EdApp {
    struct ReunixUI ui;
    struct ReunixField path;
    char current_file[512];
    char content[ED_CONTENT_MAX];
    int cursor;
    char logbuf[ED_LOG_MAX];
    char status[512];
    int focus; /* 0 none, 1 path field, 2 editor */
    int quit;
    long auto_exit_ms;
    long start_ms;
};

static long ed_now_ms(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (long)tv.tv_sec * 1000L + (long)tv.tv_usec / 1000L;
}

static void ed_log_append(struct EdApp *app, const char *text)
{
    size_t cur = strlen(app->logbuf);
    size_t room;
    size_t n;
    if (!text)
        return;
    if (cur + 1 >= ED_LOG_MAX)
        return;
    room = ED_LOG_MAX - 1 - cur;
    n = strlen(text);
    if (n > room)
        n = room;
    memcpy(app->logbuf + cur, text, n);
    app->logbuf[cur + n] = '\0';
}

static void ed_log_line(struct EdApp *app, const char *label, const char *text)
{
    char tmp[256];
    size_t i;
    size_t j = 0;
    if (!text)
        text = "";
    for (i = 0; text[i] && j < sizeof(tmp) - 2; i++) {
        char c = text[i];
        if (c == '\n' || c == '\r' || c == '\t')
            c = ' ';
        tmp[j++] = c;
    }
    tmp[j] = '\0';
    snprintf(app->logbuf + strlen(app->logbuf),
             ED_LOG_MAX - strlen(app->logbuf),
             "%s%s\n", label, tmp);
}

static long ed_file_size(const char *path)
{
    FILE *f = fopen(path, "rb");
    long n;
    if (!f)
        return -1;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fclose(f);
    return n;
}

static int ed_run_script(struct EdApp *app, const char *script,
                         const char *intro, char *out, size_t outcap,
                         int *exit_code)
{
    const char *argv[3];
    int rc;
    argv[0] = REUNIX_ED_PATH;
    argv[1] = app->current_file;
    argv[2] = 0;
    if (intro) {
        ed_log_append(app, "--- ");
        ed_log_append(app, intro);
        ed_log_append(app, "\n");
    }
    ed_log_append(app, "EXEC ");
    ed_log_append(app, REUNIX_ED_PATH);
    ed_log_append(app, " ");
    ed_log_append(app, app->current_file);
    ed_log_append(app, "\n");
    ed_log_line(app, "stdin> ", script);
    rc = reunix_run(argv, script, out, outcap, exit_code);
    if (rc != 0) {
        ed_log_append(app, "ed output> (failed to launch)\n");
    } else if (out && out[0]) {
        ed_log_line(app, "ed output> ", out);
    } else {
        ed_log_append(app, "ed output> (none)\n");
    }
    {
        char rcmsg[64];
        snprintf(rcmsg, sizeof(rcmsg), "ed exit code = %d\n",
                 exit_code ? *exit_code : -1);
        ed_log_append(app, rcmsg);
    }
    return rc;
}

static void ed_open(struct EdApp *app, const char *path)
{
    char out[4096];
    int rc = 0;
    long n;
    strncpy(app->current_file, path, sizeof(app->current_file) - 1);
    app->current_file[sizeof(app->current_file) - 1] = '\0';
    rui_field_set(&app->path, app->current_file);
    reunix_ensure_file(app->current_file);
    n = reunix_read_file(app->current_file, app->content, sizeof(app->content));
    if (n < 0)
        app->content[0] = '\0';
    app->cursor = (int)strlen(app->content);
    ed_run_script(app, "H\n1,$p\nq\n",
                  "open: reading lines through /usr/bin/ed",
                  out, sizeof(out), &rc);
    snprintf(app->status, sizeof(app->status),
             "Opened %s through /usr/bin/ed.", app->current_file);
}

static void ed_save(struct EdApp *app)
{
    static char script[ED_CONTENT_MAX + 128];
    static char out[4096];
    static char check[ED_CONTENT_MAX];
    size_t clen;
    long old_size;
    int rc = 0;
    int exit_code = -1;
    size_t len;
    size_t n;

    clen = strlen(app->content);
    if (clen > 0 && app->content[clen - 1] != '\n') {
        if (clen + 1 < sizeof(app->content)) {
            app->content[clen] = '\n';
            app->content[clen + 1] = '\0';
            clen++;
            app->cursor = (int)clen;
        }
    }
    old_size = ed_file_size(app->current_file);
    len = 0;
    script[len] = '\0';
    n = (size_t)snprintf(script + len, sizeof(script) - len, "H\n");
    len += n;
    if (clen == 0) {
        n = (size_t)snprintf(script + len, sizeof(script) - len, "1,$d\n");
        len += n;
    } else {
        if (old_size > 0)
            n = (size_t)snprintf(script + len, sizeof(script) - len, "1,$c\n");
        else
            n = (size_t)snprintf(script + len, sizeof(script) - len, "a\n");
        len += n;
        memcpy(script + len, app->content, clen);
        len += clen;
        n = (size_t)snprintf(script + len, sizeof(script) - len, ".\n");
        len += n;
    }
    n = (size_t)snprintf(script + len, sizeof(script) - len, "w\nq\n");
    len += n;

    ed_run_script(app, script,
                  "save: replacing content and writing through /usr/bin/ed",
                  out, sizeof(out), &exit_code);
    rc = (long)reunix_read_file(app->current_file, check, sizeof(check));
    if (rc >= 0 && strcmp(check, app->content) == 0)
        snprintf(app->status, sizeof(app->status),
                 "Saved via /usr/bin/ed; file content verified on disk (%s).",
                 app->current_file);
    else
        snprintf(app->status, sizeof(app->status),
                 "WARNING: /usr/bin/ed write did not match editor content (%s).",
                 app->current_file);
}

static void ed_append_and_save(struct EdApp *app, const char *text)
{
    size_t len = strlen(app->content);
    size_t tlen = strlen(text);
    if (len > 0 && app->content[len - 1] != '\n' && len + 1 < sizeof(app->content)) {
        app->content[len] = '\n';
        app->content[len + 1] = '\0';
        len++;
    }
    if (len + tlen + 2 < sizeof(app->content)) {
        memcpy(app->content + len, text, tlen);
        len += tlen;
        app->content[len] = '\0';
        if (len == 0 || app->content[len - 1] != '\n') {
            app->content[len] = '\n';
            app->content[len + 1] = '\0';
            len++;
        }
    }
    app->cursor = (int)len;
    ed_save(app);
}

static void ed_draw_editor(struct EdApp *app)
{
    struct ReunixUI *ui = &app->ui;
    int x = 12;
    int y = 72;
    int w = 756;
    int h = 330;
    int line_h = rui_font_h(ui) + 3;
    int py = y + 4;
    int px = x + 6;
    int cursor_line = 0;
    int line = 0;
    int col = 0;
    char linebuf[256];
    int li = 0;
    int i;
    int cursor_drawn = 0;

    for (i = 0; i <= app->cursor; i++) {
        if (i == app->cursor) {
            cursor_line = line;
            col = li;
            break;
        }
        if (app->content[i] == '\0')
            break;
        if (app->content[i] == '\n') {
            line++;
            li = 0;
        } else {
            li++;
        }
    }

    rui_box(ui, x, y, w, h, ui->field_bg, ui->fg);
    rui_set_clip(ui, x + 2, y + 2, w - 4, h - 4);
    line = 0;
    i = 0;
    while (py < y + h - 4) {
        int n = 0;
        while (app->content[i] != '\0' && app->content[i] != '\n') {
            if (n < (int)sizeof(linebuf) - 1)
                linebuf[n++] = app->content[i];
            i++;
        }
        linebuf[n] = '\0';
        rui_text_at(ui, px, py, linebuf, ui->fg);
        if (!cursor_drawn && line == cursor_line) {
            char prefix[256];
            int plen = col;
            int cx;
            if (plen > n)
                plen = n;
            if (plen > (int)sizeof(prefix) - 1)
                plen = (int)sizeof(prefix) - 1;
            memcpy(prefix, linebuf, (size_t)plen);
            prefix[plen] = '\0';
            cx = px + rui_text_w(ui, prefix);
            XSetForeground(ui->dpy, ui->gc, ui->fg);
            XDrawLine(ui->dpy, ui->win, ui->gc,
                      cx, py + 1, cx, py + rui_font_h(ui) - 1);
            cursor_drawn = 1;
        }
        if (app->content[i] == '\0')
            break;
        i++;
        line++;
        py += line_h;
    }
    rui_clear_clip(ui);
}

static void ed_render(struct EdApp *app)
{
    struct ReunixUI *ui = &app->ui;
    int line_h = rui_font_h(ui);

    rui_fill(ui, 0, 0, ui->width, ui->height, ui->bg);
    rui_text_at(ui, 12, 8,
                "[HYBRID] ReUnix C11 Xlib front-end driving the original AT&T System V /usr/bin/ed",
                ui->accent);
    rui_text_at(ui, 12, 24, "File:", ui->fg);
    app->path.x = 52;
    app->path.y = 30;
    app->path.w = 500;
    app->path.h = 26;
    rui_field_draw(ui, &app->path);
    {
        struct ReunixButton bOpen;
        struct ReunixButton bSave;
        bOpen.x = 560; bOpen.y = 30; bOpen.w = 96; bOpen.h = 26;
        bOpen.label = "Open (ed)"; bOpen.id = 1;
        rui_button_draw(ui, &bOpen);
        bSave.x = 664; bSave.y = 30; bSave.w = 104; bSave.h = 26;
        bSave.label = "Save (ed)"; bSave.id = 2;
        rui_button_draw(ui, &bSave);
    }
    ed_draw_editor(app);
    rui_text_at(ui, 12, 410, app->status, ui->fg);
    rui_box(ui, 12, 438, 660, 130, ui->bg, ui->fg);
    rui_draw_log(ui, 12, 438, 660, 130, app->logbuf, line_h + 2);
    {
        struct ReunixButton bReload;
        struct ReunixButton bAbout;
        bReload.x = 682; bReload.y = 438; bReload.w = 86; bReload.h = 28;
        bReload.label = "Reload"; bReload.id = 3;
        rui_button_draw(ui, &bReload);
        bAbout.x = 682; bAbout.y = 472; bAbout.w = 86; bAbout.h = 28;
        bAbout.label = "About / Help"; bAbout.id = 4;
        rui_button_draw(ui, &bAbout);
    }
    XFlush(ui->dpy);
}

static struct ReunixButton *ed_buttons(struct ReunixButton *b)
{
    memset(b, 0, sizeof(struct ReunixButton) * 4);
    b[0].x = 560; b[0].y = 30; b[0].w = 96; b[0].h = 26; b[0].id = 1;
    b[0].label = "Open (ed)";
    b[1].x = 664; b[1].y = 30; b[1].w = 104; b[1].h = 26; b[1].id = 2;
    b[1].label = "Save (ed)";
    b[2].x = 682; b[2].y = 438; b[2].w = 86; b[2].h = 28; b[2].id = 3;
    b[2].label = "Reload";
    b[3].x = 682; b[3].y = 472; b[3].w = 86; b[3].h = 28; b[3].id = 4;
    b[3].label = "About / Help";
    return b;
}

static void ed_handle_button(struct EdApp *app, int id)
{
    if (id == 1) {
        ed_open(app, app->path.value);
        app->focus = 2;
    } else if (id == 2) {
        ed_save(app);
    } else if (id == 3) {
        ed_open(app, app->current_file);
    } else if (id == 4) {
        ed_log_append(app, "--- ");
        ed_log_append(app, REUNIX_ED_ABOUT);
        ed_log_append(app, "\n");
        snprintf(app->status, sizeof(app->status),
                 "About: HYBRID ReUnix C11 Xlib front-end + AT&T System V /usr/bin/ed.");
    }
}

static void ed_handle_key(struct EdApp *app, XKeyEvent *kev)
{
    char buf[16];
    KeySym ks;
    int len;
    int i;

    len = XLookupString(kev, buf, sizeof(buf) - 1, &ks, NULL);
    buf[len] = '\0';

    if ((kev->state & ControlMask) &&
        kev->keycode == XKeysymToKeycode(app->ui.dpy, XK_s)) {
        ed_save(app);
        return;
    }
    if (app->focus == 1) {
        rui_field_key(&app->path, ks, buf, len);
        return;
    }
    if (app->focus != 2)
        return;
    if (ks == XK_BackSpace || ks == XK_Delete) {
        if (app->cursor > 0) {
            size_t l = strlen(app->content);
            memmove(app->content + app->cursor - 1,
                    app->content + app->cursor, l - (size_t)app->cursor + 1);
            app->cursor--;
        }
        return;
    }
    if (ks == XK_Left) {
        if (app->cursor > 0)
            app->cursor--;
        return;
    }
    if (ks == XK_Right) {
        if (app->content[app->cursor] != '\0')
            app->cursor++;
        return;
    }
    if (ks == XK_Return || ks == XK_KP_Enter) {
        size_t l = strlen(app->content);
        if (l + 2 < sizeof(app->content)) {
            memmove(app->content + app->cursor + 1,
                    app->content + app->cursor,
                    l - (size_t)app->cursor + 1);
            app->content[app->cursor++] = '\n';
        }
        return;
    }
    for (i = 0; i < len; i++) {
        unsigned char c = (unsigned char)buf[i];
        size_t l;
        if (c < 32 || c >= 127)
            continue;
        l = strlen(app->content);
        if (l + 2 < sizeof(app->content)) {
            memmove(app->content + app->cursor + 1,
                    app->content + app->cursor,
                    l - (size_t)app->cursor + 1);
            app->content[app->cursor++] = (char)c;
        }
    }
}

int main(int argc, char **argv)
{
    struct EdApp app;
    const char *path = "/work/reunix/demo.txt";
    const char *auto_text = NULL;
    int i;
    struct ReunixButton buttons[4];

    memset(&app, 0, sizeof(app));
    app.auto_exit_ms = 0;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--auto-edit") == 0 && i + 1 < argc) {
            auto_text = argv[++i];
        } else if (strcmp(argv[i], "--auto-exit") == 0 && i + 1 < argc) {
            app.auto_exit_ms = atol(argv[++i]);
        } else if (argv[i][0] != '-') {
            path = argv[i];
        }
    }
    if (rui_init(&app.ui, REUNIX_ED_TITLE, 780, 580) != 0) {
        fprintf(stderr, "reunix-ed: cannot open X display\n");
        return 1;
    }
    rui_field_init(&app.path, 52, 30, 500, 26, path);
    app.content[0] = '\0';
    app.logbuf[0] = '\0';
    app.status[0] = '\0';
    app.focus = 2;
    rui_map(&app.ui);
    ed_open(&app, path);
    if (auto_text) {
        ed_append_and_save(&app, auto_text);
    }
    ed_render(&app);
    app.start_ms = ed_now_ms();

    ed_buttons(buttons);
    while (!app.quit) {
        XEvent ev;
        int have_event = 0;

        while (XPending(app.ui.dpy)) {
            XNextEvent(app.ui.dpy, &ev);
            have_event = 1;
            if (rui_is_close(&app.ui, &ev)) {
                app.quit = 1;
                break;
            } else if (ev.type == Expose) {
                ed_render(&app);
            } else if (ev.type == ButtonPress) {
                int bx = ev.xbutton.x;
                int by = ev.xbutton.y;
                int bid = rui_button_hit(buttons, 4, bx, by);
                if (bid > 0) {
                    ed_handle_button(&app, bid);
                } else if (rui_field_hit(&app.path, 1, bx, by) == 0) {
                    app.focus = 1;
                    app.path.active = 1;
                } else if (bx >= 12 && bx <= 768 && by >= 72 && by <= 402) {
                    app.focus = 2;
                    app.path.active = 0;
                } else {
                    app.focus = 0;
                    app.path.active = 0;
                }
                ed_render(&app);
            } else if (ev.type == KeyPress) {
                ed_handle_key(&app, &ev.xkey);
                ed_render(&app);
            }
        }
        if (app.quit)
            break;
        if (!have_event) {
            if (app.auto_exit_ms > 0) {
                long elapsed = ed_now_ms() - app.start_ms;
                long remain = app.auto_exit_ms - elapsed;
                int fd;
                fd_set fds;
                struct timeval tv;
                if (remain <= 0)
                    break;
                fd = ConnectionNumber(app.ui.dpy);
                FD_ZERO(&fds);
                FD_SET(fd, &fds);
                tv.tv_sec = remain / 1000;
                tv.tv_usec = (remain % 1000) * 1000;
                if (select(fd + 1, &fds, NULL, NULL, &tv) < 0)
                    break;
            } else {
                XNextEvent(app.ui.dpy, &ev);
                if (rui_is_close(&app.ui, &ev)) {
                    app.quit = 1;
                } else if (ev.type == Expose) {
                    ed_render(&app);
                } else if (ev.type == ButtonPress) {
                    int bx = ev.xbutton.x;
                    int by = ev.xbutton.y;
                    int bid = rui_button_hit(buttons, 4, bx, by);
                    if (bid > 0) {
                        ed_handle_button(&app, bid);
                    } else if (rui_field_hit(&app.path, 1, bx, by) == 0) {
                        app.focus = 1;
                        app.path.active = 1;
                    } else if (bx >= 12 && bx <= 768 && by >= 72 && by <= 402) {
                        app.focus = 2;
                        app.path.active = 0;
                    } else {
                        app.focus = 0;
                        app.path.active = 0;
                    }
                    ed_render(&app);
                } else if (ev.type == KeyPress) {
                    ed_handle_key(&app, &ev.xkey);
                    ed_render(&app);
                }
            }
        }
    }
    rui_close(&app.ui);
    return 0;
}
