/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Standard GLib 2.0 + Cairo Xlib test compiled via i386-trueunix-cc +
 * i386-trueunix-pkg-config and verified against /usr/bin/Xorg in QEMU.
 */

#include <glib.h>
#include <gio/gio.h>
#include <cairo.h>
#include <cairo-xlib.h>
#include <X11/Xlib.h>
#include <stdio.h>
#include <string.h>

struct app_ctx {
    GMainLoop *loop;
    Display *dpy;
    Window win;
    int ticks;
};

static gboolean on_tick(gpointer data)
{
    struct app_ctx *ctx = (struct app_ctx *)data;
    cairo_surface_t *surf;
    cairo_t *cr;

    ctx->ticks++;
    surf = cairo_xlib_surface_create(ctx->dpy, ctx->win, NULL, 360, 220);
    cr = cairo_create(surf);
    cairo_set_source_rgb(cr, 0.15, 0.35, 0.55);
    cairo_rectangle(cr, 16.0, 16.0, 328.0, 188.0);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_rectangle(cr, 16.0, 16.0, 328.0, 188.0);
    cairo_stroke(cr);
    cairo_move_to(cr, 40.0, 100.0);
    cairo_show_text(cr, "TRUE UNIX GLIB CAIRO");
    cairo_surface_flush(surf);
    cairo_destroy(cr);
    cairo_surface_destroy(surf);

    g_main_loop_quit(ctx->loop);
    return FALSE;
}

int main(void)
{
    GString *s;
    GList *lst = NULL;
    struct app_ctx ctx;
    XEvent ev;

    s = g_string_new("TrueUnix");
    g_string_append(s, "-MATE");
    if (strcmp(s->str, "TrueUnix-MATE") != 0) {
        printf("FAIL glib GString\n");
        return 1;
    }
    g_string_free(s, TRUE);

    lst = g_list_append(lst, (gpointer)"a");
    lst = g_list_append(lst, (gpointer)"b");
    if (g_list_length(lst) != 2U) {
        printf("FAIL glib GList\n");
        return 1;
    }
    g_list_free(lst);

    ctx.dpy = XOpenDisplay(":0");
    if (ctx.dpy == NULL) {
        printf("FAIL glib-cairo XOpenDisplay\n");
        return 1;
    }
    ctx.win = XCreateSimpleWindow(ctx.dpy, XRootWindow(ctx.dpy, 0),
                                  120, 100, 360, 220, 2,
                                  XWhitePixel(ctx.dpy, 0), 0x001b263bU);
    XSelectInput(ctx.dpy, ctx.win, ExposureMask);
    XMapWindow(ctx.dpy, ctx.win);
    XNextEvent(ctx.dpy, &ev);

    ctx.ticks = 0;
    ctx.loop = g_main_loop_new(NULL, FALSE);
    g_idle_add(on_tick, &ctx);
    g_main_loop_run(ctx.loop);
    g_main_loop_unref(ctx.loop);

    XDestroyWindow(ctx.dpy, ctx.win);
    XCloseDisplay(ctx.dpy);

    if (ctx.ticks != 1) {
        printf("FAIL glib mainloop\n");
        return 1;
    }
    printf("REUNIX_GLIB_CAIRO_OK\n");
    return 0;
}
