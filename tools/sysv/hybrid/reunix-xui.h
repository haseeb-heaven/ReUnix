/*
 * Minimal ReUnix Xlib widget helpers for the HYBRID C11 front-ends.
 * Pure C, plain X11R5 Xlib (no Qt / C++).
 */
#ifndef REUNIX_XUI_H
#define REUNIX_XUI_H

#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <X11/Xatom.h>

#define RUI_FIELD_MAX 512

struct ReunixUI {
    Display *dpy;
    int screen;
    Window win;
    GC gc;
    XFontStruct *font;
    Atom wm_delete;
    int width;
    int height;
    unsigned long bg;
    unsigned long fg;
    unsigned long field_bg;
    unsigned long button_bg;
    unsigned long accent;
    unsigned long muted;
};

struct ReunixField {
    int x;
    int y;
    int w;
    int h;
    char value[RUI_FIELD_MAX];
    int active;
};

struct ReunixButton {
    int x;
    int y;
    int w;
    int h;
    const char *label;
    int id;
};

static unsigned long rui_color(Display *dpy, int screen, const char *name,
                               unsigned long fallback)
{
    Colormap cmap = DefaultColormap(dpy, screen);
    XColor exact;
    XColor screen_def;
    if (XAllocNamedColor(dpy, cmap, name, &screen_def, &exact))
        return screen_def.pixel;
    return fallback;
}

static int rui_init(struct ReunixUI *ui, const char *title, int w, int h)
{
    memset(ui, 0, sizeof(*ui));
    ui->dpy = XOpenDisplay(NULL);
    if (!ui->dpy)
        return -1;
    ui->screen = DefaultScreen(ui->dpy);
    ui->width = w;
    ui->height = h;
    ui->win = XCreateSimpleWindow(ui->dpy,
                                  RootWindow(ui->dpy, ui->screen),
                                  0, 0, (unsigned int)w, (unsigned int)h,
                                  1,
                                  BlackPixel(ui->dpy, ui->screen),
                                  WhitePixel(ui->dpy, ui->screen));
    XSelectInput(ui->dpy, ui->win,
                 ExposureMask | ButtonPressMask | KeyPressMask |
                 StructureNotifyMask);
    XStoreName(ui->dpy, ui->win, title);
    XSetIconName(ui->dpy, ui->win, "ReUnix");
    ui->wm_delete = XInternAtom(ui->dpy, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(ui->dpy, ui->win, &ui->wm_delete, 1);

    ui->gc = XCreateGC(ui->dpy, ui->win, 0, NULL);
    ui->font = XLoadQueryFont(ui->dpy, "fixed");
    if (ui->font)
        XSetFont(ui->dpy, ui->gc, ui->font->fid);

    ui->bg = rui_color(ui->dpy, ui->screen, "white",
                       WhitePixel(ui->dpy, ui->screen));
    ui->fg = rui_color(ui->dpy, ui->screen, "black",
                       BlackPixel(ui->dpy, ui->screen));
    ui->field_bg = rui_color(ui->dpy, ui->screen, "white",
                             WhitePixel(ui->dpy, ui->screen));
    ui->button_bg = rui_color(ui->dpy, ui->screen, "gray",
                              WhitePixel(ui->dpy, ui->screen));
    ui->accent = rui_color(ui->dpy, ui->screen, "navy",
                           BlackPixel(ui->dpy, ui->screen));
    ui->muted = rui_color(ui->dpy, ui->screen, "dimgray",
                          BlackPixel(ui->dpy, ui->screen));
    return 0;
}

static void rui_close(struct ReunixUI *ui)
{
    if (ui->font)
        XFreeFont(ui->dpy, ui->font);
    if (ui->gc)
        XFreeGC(ui->dpy, ui->gc);
    if (ui->win)
        XDestroyWindow(ui->dpy, ui->win);
    if (ui->dpy)
        XCloseDisplay(ui->dpy);
}

static void rui_map(struct ReunixUI *ui)
{
    XMapWindow(ui->dpy, ui->win);
    XFlush(ui->dpy);
}

static int rui_font_h(struct ReunixUI *ui)
{
    if (!ui->font)
        return 14;
    return ui->font->ascent + ui->font->descent;
}

static int rui_text_w(struct ReunixUI *ui, const char *s)
{
    if (!ui->font)
        return (int)strlen(s) * 7;
    return XTextWidth(ui->font, s, (int)strlen(s));
}

static void rui_fill(struct ReunixUI *ui, int x, int y, int w, int h,
                     unsigned long color)
{
    XSetForeground(ui->dpy, ui->gc, color);
    XFillRectangle(ui->dpy, ui->win, ui->gc, x, y,
                   (unsigned int)w, (unsigned int)h);
}

static void rui_box(struct ReunixUI *ui, int x, int y, int w, int h,
                    unsigned long fill, unsigned long border)
{
    rui_fill(ui, x, y, w, h, fill);
    XSetForeground(ui->dpy, ui->gc, border);
    XDrawRectangle(ui->dpy, ui->win, ui->gc, x, y,
                   (unsigned int)(w - 1), (unsigned int)(h - 1));
}

static void rui_text_at(struct ReunixUI *ui, int x, int y, const char *s,
                        unsigned long color)
{
    int base = y + (ui->font ? ui->font->ascent : 11);
    XSetForeground(ui->dpy, ui->gc, color);
    XDrawString(ui->dpy, ui->win, ui->gc, x, base, s, (int)strlen(s));
}

static void rui_set_clip(struct ReunixUI *ui, int x, int y, int w, int h)
{
    XRectangle r;
    r.x = (short)x;
    r.y = (short)y;
    r.width = (unsigned short)w;
    r.height = (unsigned short)h;
    XSetClipRectangles(ui->dpy, ui->gc, 0, 0, &r, 1, Unsorted);
}

static void rui_clear_clip(struct ReunixUI *ui)
{
    XSetClipMask(ui->dpy, ui->gc, None);
}

static void rui_field_init(struct ReunixField *f, int x, int y, int w, int h,
                           const char *value)
{
    memset(f, 0, sizeof(*f));
    f->x = x;
    f->y = y;
    f->w = w;
    f->h = h;
    if (value) {
        strncpy(f->value, value, RUI_FIELD_MAX - 1);
        f->value[RUI_FIELD_MAX - 1] = '\0';
    }
}

static void rui_field_draw(struct ReunixUI *ui, struct ReunixField *f)
{
    int pad = 6;
    rui_box(ui, f->x, f->y, f->w, f->h, ui->field_bg,
            f->active ? ui->accent : ui->fg);
    rui_set_clip(ui, f->x + 2, f->y + 2, f->w - 4, f->h - 4);
    rui_text_at(ui, f->x + pad, f->y + (f->h - rui_font_h(ui)) / 2,
                f->value, ui->fg);
    if (f->active) {
        int tw = rui_text_w(ui, f->value);
        int cx = f->x + pad + tw;
        int ch = rui_font_h(ui);
        int cy = f->y + (f->h - ch) / 2;
        XSetForeground(ui->dpy, ui->gc, ui->fg);
        XDrawLine(ui->dpy, ui->win, ui->gc, cx, cy + 1, cx, cy + ch - 1);
    }
    rui_clear_clip(ui);
}

static void rui_field_set(struct ReunixField *f, const char *value)
{
    strncpy(f->value, value, RUI_FIELD_MAX - 1);
    f->value[RUI_FIELD_MAX - 1] = '\0';
}

static int rui_field_key(struct ReunixField *f, KeySym ks, const char *chars, int len)
{
    size_t cur;
    int i;
    if (!f->active)
        return 0;
    cur = strlen(f->value);
    if (ks == XK_BackSpace || ks == XK_Delete) {
        if (cur > 0) {
            f->value[cur - 1] = '\0';
            return 1;
        }
        return 0;
    }
    for (i = 0; i < len; i++) {
        unsigned char c = (unsigned char)chars[i];
        if (c < 32 || c >= 127)
            continue;
        if (cur + 1 < RUI_FIELD_MAX) {
            f->value[cur++] = (char)c;
            f->value[cur] = '\0';
            return 1;
        }
    }
    return 0;
}

static void rui_button_draw(struct ReunixUI *ui, struct ReunixButton *b)
{
    int tw;
    int th;
    int tx;
    int ty;
    rui_box(ui, b->x, b->y, b->w, b->h, ui->button_bg, ui->fg);
    tw = rui_text_w(ui, b->label);
    th = rui_font_h(ui);
    tx = b->x + (b->w - tw) / 2;
    if (tx < b->x + 2)
        tx = b->x + 2;
    ty = b->y + (b->h - th) / 2;
    rui_set_clip(ui, b->x + 1, b->y + 1, b->w - 2, b->h - 2);
    rui_text_at(ui, tx, ty, b->label, ui->fg);
    rui_clear_clip(ui);
}

static int rui_button_hit(struct ReunixButton *buttons, int nbuttons, int x, int y)
{
    int i;
    for (i = 0; i < nbuttons; i++) {
        struct ReunixButton *b = &buttons[i];
        if (x >= b->x && x < b->x + b->w && y >= b->y && y < b->y + b->h)
            return b->id;
    }
    return -1;
}

static int rui_field_hit(struct ReunixField *fields, int nfields, int x, int y)
{
    int i;
    for (i = 0; i < nfields; i++) {
        struct ReunixField *f = &fields[i];
        if (x >= f->x && x < f->x + f->w && y >= f->y && y < f->y + f->h)
            return i;
    }
    return -1;
}

static void rui_draw_log(struct ReunixUI *ui, int x, int y, int w, int h,
                         const char *text, int line_h)
{
    int total = 0;
    int visible;
    int skip;
    int idx = 0;
    int col = 0;
    int py = y;
    const char *p;
    const char *line_start;
    char linebuf[256];

    if (!text)
        return;
    total = 1;
    for (p = text; *p; p++) {
        if (*p == '\n')
            total++;
    }
    visible = h / line_h;
    if (visible < 1)
        visible = 1;
    skip = total > visible ? total - visible : 0;

    rui_set_clip(ui, x, y, w, h);
    line_start = text;
    for (p = text; ; p++) {
        if (*p == '\n' || *p == '\0') {
            if (idx >= skip) {
                int n = (int)(p - line_start);
                if (n > (int)sizeof(linebuf) - 1)
                    n = (int)sizeof(linebuf) - 1;
                memcpy(linebuf, line_start, (size_t)n);
                linebuf[n] = '\0';
                rui_text_at(ui, x + 4, py, linebuf, ui->fg);
                py += line_h;
            }
            idx++;
            line_start = p + 1;
            if (*p == '\0')
                break;
            if (py >= y + h)
                break;
        }
    }
    rui_clear_clip(ui);
    (void)col;
}

static int rui_is_close(struct ReunixUI *ui, XEvent *ev)
{
    if (ev->type == ClientMessage && (Atom)ev->xclient.data.l[0] == ui->wm_delete)
        return 1;
    if (ev->type == DestroyNotify)
        return 1;
    return 0;
}

#endif
