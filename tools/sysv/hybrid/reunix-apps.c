/*
 * ReUnix Application Launcher - standalone C11 / Xlib launcher that labels
 * every entry ORIGINAL (AT&T Unix), MODERN (KDE) or HYBRID (C11 Xlib
 * front-end driving an original Unix tool). Runs on UnixWare 1.0 in QEMU.
 * The launcher is pure C; upstream KDE/Qt stays third-party C++.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "reunix-prov.h"
#include "reunix-xui.h"

struct LaunchSpec {
    const char *kind;
    const char *label;
    const char *info;
    int argc;
    const char *argv[12];
};

static const struct LaunchSpec specs[] = {
    { "ORIGINAL",
      "ORIGINAL - ed (/usr/bin/ed, AT&T System V)",
      "ORIGINAL: AT&T UNIX System V /usr/bin/ed (Univel ed.sl 1.1 1.0, 10/31/92) run in kvt.",
      10,
      { REUNIX_KVT_PATH, "-vt_bg", "black", "-vt_fg", "white", "-T",
        "[ORIGINAL] ed - AT&T System V /usr/bin/ed", "-e", "/usr/bin/ed",
        "/work/reunix/ed_scratch.txt" } },
    { "ORIGINAL",
      "ORIGINAL - vi (/usr/bin/vi, AT&T System V)",
      "ORIGINAL: AT&T UNIX System V /usr/bin/vi (Univel vi.sl 1.1 1.0, 10/31/92) run in kvt.",
      10,
      { REUNIX_KVT_PATH, "-vt_bg", "black", "-vt_fg", "white", "-T",
        "[ORIGINAL] vi - AT&T System V /usr/bin/vi", "-e", "/usr/bin/vi",
        "/work/reunix/vi_scratch.txt" } },
    { "ORIGINAL",
      "ORIGINAL - sh (/bin/sh, AT&T System V)",
      "ORIGINAL: AT&T UNIX System V /bin/sh (Univel sh.sl 1.1 1.0, 10/31/92) run in kvt.",
      9,
      { REUNIX_KVT_PATH, "-vt_bg", "black", "-vt_fg", "white", "-T",
        "[ORIGINAL] sh - AT&T System V /bin/sh", "-e", "/bin/sh" } },
    { "MODERN",
      "MODERN - kwm (KDE 1.1.2 Window Manager)",
      "MODERN layer: KDE 1.1.2 kwm window manager (third-party C++/Qt).\n"
      "kwm is already running as the desktop window manager.\n"
      "It is not an AT&T Unix component; it is the modern KDE layer.",
      0, { 0 } },
    { "MODERN",
      "MODERN - kpanel (KDE 1.1.2 Panel)",
      "MODERN layer: KDE 1.1.2 kpanel desktop panel (third-party C++/Qt).\n"
      "kpanel provides the KDE panel and application menu.\n"
      "It is not an AT&T Unix component; it is the modern KDE layer.",
      0, { 0 } },
    { "HYBRID",
      "HYBRID - ReUnix Editor (C11 Xlib + /usr/bin/ed)",
      "HYBRID: ReUnix C11 Xlib window driving the original AT&T System V /usr/bin/ed.",
      2,
      { "/work/reunix/bin/reunix-ed", "/work/reunix/demo.txt" } },
    { "HYBRID",
      "HYBRID - ReUnix Terminal (kvt + /bin/sh)",
      "HYBRID: KDE 1.1.2 kvt terminal running the original AT&T System V /bin/sh.",
      9,
      { REUNIX_KVT_PATH, "-vt_bg", "black", "-vt_fg", "white", "-T",
        "[HYBRID] ReUnix Terminal - kvt + AT&T System V /bin/sh", "-e", "/bin/sh" } },
    { "HYBRID",
      "HYBRID - ReUnix Files (C11 Xlib + ls/cp/mv/tar/compress)",
      "HYBRID: ReUnix C11 Xlib window driving the original AT&T System V ls/cp/mv/tar/compress.",
      2,
      { "/work/reunix/bin/reunix-fm", "/work/reunix" } }
};

#define NSPECS ((int)(sizeof(specs) / sizeof(specs[0])))

struct AppsApp {
    struct ReunixUI ui;
    char info[2048];
    int show_about;
    int quit;
};

static void apps_set_info(struct AppsApp *app, const char *text)
{
    strncpy(app->info, text ? text : "", sizeof(app->info) - 1);
    app->info[sizeof(app->info) - 1] = '\0';
}

static void apps_buttons_normal(struct ReunixButton *b)
{
    int i;
    int y;
    memset(b, 0, sizeof(struct ReunixButton) * (NSPECS + 2));
    for (i = 0; i < NSPECS; i++) {
        b[i].x = 28;
        b[i].w = 640;
        b[i].h = 30;
        b[i].id = i + 1;
        b[i].label = specs[i].label;
    }
    y = 88;
    for (i = 0; i < 3; i++) {
        b[i].y = y;
        y += 36;
    }
    y = 246;
    for (i = 3; i < 5; i++) {
        b[i].y = y;
        y += 36;
    }
    y = 362;
    for (i = 5; i < 8; i++) {
        b[i].y = y;
        y += 36;
    }
    b[NSPECS].x = 28; b[NSPECS].y = 540;
    b[NSPECS].w = 300; b[NSPECS].h = 32;
    b[NSPECS].id = 90;
    b[NSPECS].label = "About / Help - provenance legend";
    b[NSPECS + 1].x = 390; b[NSPECS + 1].y = 540;
    b[NSPECS + 1].w = 180; b[NSPECS + 1].h = 32;
    b[NSPECS + 1].id = 91;
    b[NSPECS + 1].label = "Close launcher";
}

static void apps_buttons_about(struct ReunixButton *b)
{
    memset(b, 0, sizeof(struct ReunixButton) * 2);
    b[0].x = 200; b[0].y = 560; b[0].w = 200; b[0].h = 32;
    b[0].id = 92;
    b[0].label = "Back to launcher";
    b[1].x = 420; b[1].y = 560; b[1].w = 180; b[1].h = 32;
    b[1].id = 91;
    b[1].label = "Close launcher";
}

static void apps_draw_wrapped(struct ReunixUI *ui, int x, int y, int maxw,
                              const char *text, int line_h)
{
    char line[200];
    int li = 0;
    int py = y;
    const char *p = text;
    while (*p && py < ui->height - 10) {
        line[li++] = *p;
        line[li] = '\0';
        if (*p == '\n' || rui_text_w(ui, line) > maxw) {
            if (*p != '\n') {
                line[li - 1] = '\0';
                p--;
            }
            rui_text_at(ui, x, py, line, ui->fg);
            py += line_h;
            li = 0;
            line[0] = '\0';
        }
        p++;
    }
    if (li > 0)
        rui_text_at(ui, x, py, line, ui->fg);
}

static void apps_render(struct AppsApp *app)
{
    struct ReunixUI *ui = &app->ui;
    struct ReunixButton b[NSPECS + 2];
    int line_h = rui_font_h(ui);
    int i;

    rui_fill(ui, 0, 0, ui->width, ui->height, ui->bg);
    if (app->show_about) {
        rui_text_at(ui, 16, 12,
                    "About ReUnix Applications - ORIGINAL / MODERN / HYBRID",
                    ui->accent);
        rui_box(ui, 16, 40, 668, 500, ui->bg, ui->fg);
        rui_set_clip(ui, 24, 44, 652, 492);
        apps_draw_wrapped(ui, 24, 48, 640, REUNIX_APPS_ABOUT, line_h + 3);
        rui_clear_clip(ui);
        apps_buttons_about(b);
        rui_button_draw(ui, &b[0]);
        rui_button_draw(ui, &b[1]);
        XFlush(ui->dpy);
        return;
    }

    rui_text_at(ui, 16, 10,
                "ReUnix Applications - ORIGINAL | MODERN | HYBRID", ui->accent);
    rui_text_at(ui, 16, 34,
                "AT&T UNIX System V + KDE 1.1.2 desktop: every entry names its provenance.",
                ui->fg);
    rui_text_at(ui, 16, 62,
                "ORIGINAL - AT&T UNIX System V applications (source: UnixWare 1.0)",
                ui->fg);
    rui_text_at(ui, 16, 220,
                "MODERN - KDE 1.1.2 desktop components (Qt 1.44, third-party)",
                ui->fg);
    rui_text_at(ui, 16, 336,
                "HYBRID - ReUnix C11 Xlib front-end driving the original AT&T System V tool",
                ui->fg);
    apps_buttons_normal(b);
    for (i = 0; i < NSPECS + 2; i++)
        rui_button_draw(ui, &b[i]);
    {
        int box_y = 474;
        int box_h = 56;
        rui_box(ui, 16, box_y, 668, box_h, ui->bg, ui->fg);
        rui_set_clip(ui, 20, box_y + 2, 660, box_h - 4);
        apps_draw_wrapped(ui, 22, box_y + 4, 652, app->info, line_h + 2);
        rui_clear_clip(ui);
    }
    rui_text_at(ui, 16, 590,
                "Original binaries: ed vi sh sed awk tar cpio compress in /usr/bin, /bin, /usr/sbin",
                ui->muted);
    XFlush(ui->dpy);
}

static void apps_launch(struct AppsApp *app, int spec_index)
{
    const struct LaunchSpec *s = &specs[spec_index];
    if (s->argc == 0 || s->argv[0] == NULL) {
        apps_set_info(app, s->info);
        return;
    }
    {
        const char *argv[13];
        int i;
        for (i = 0; i < s->argc && i < 12; i++)
            argv[i] = s->argv[i];
        argv[i] = NULL;
        if (reunix_spawn(argv, 1) < 0) {
            snprintf(app->info, sizeof(app->info), "Failed to launch %s.", argv[0]);
        } else {
            snprintf(app->info, sizeof(app->info),
                     "%s: launched %s", s->kind, argv[0]);
        }
    }
}

static void apps_handle_button(struct AppsApp *app, int id)
{
    if (id == 91) {
        app->quit = 1;
    } else if (id == 92) {
        app->show_about = 0;
    } else if (id == 90) {
        app->show_about = 1;
    } else if (id >= 1 && id <= NSPECS) {
        apps_launch(app, id - 1);
    }
}

int main(int argc, char **argv)
{
    struct AppsApp app;
    struct ReunixButton b[NSPECS + 2];

    (void)argc;
    (void)argv;
    memset(&app, 0, sizeof(app));
    if (rui_init(&app.ui, REUNIX_APPS_TITLE, 700, 640) != 0) {
        fprintf(stderr, "reunix-apps: cannot open X display\n");
        return 1;
    }
    apps_set_info(&app,
                  "Select an application. ORIGINAL runs AT&T System V tools; "
                  "MODERN describes the KDE desktop; HYBRID opens a ReUnix C11 "
                  "front-end driving the original Unix tool.");
    rui_map(&app.ui);
    apps_render(&app);

    while (!app.quit) {
        XEvent ev;
        XNextEvent(app.ui.dpy, &ev);
        if (rui_is_close(&app.ui, &ev)) {
            app.quit = 1;
        } else if (ev.type == Expose) {
            apps_render(&app);
        } else if (ev.type == ButtonPress) {
            int bid;
            if (app.show_about) {
                apps_buttons_about(b);
                bid = rui_button_hit(b, 2, ev.xbutton.x, ev.xbutton.y);
                if (bid > 0)
                    apps_handle_button(&app, bid);
            } else {
                apps_buttons_normal(b);
                bid = rui_button_hit(b, NSPECS + 2,
                                     ev.xbutton.x, ev.xbutton.y);
                if (bid > 0)
                    apps_handle_button(&app, bid);
            }
            apps_render(&app);
        }
    }
    rui_close(&app.ui);
    return 0;
}
