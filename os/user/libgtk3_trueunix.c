/* ReUnix project code; not part of original Research Unix V7. */
/*
 * True Unix GTK+ 3 / GDK 3 runtime library backed by Cairo, Pango, GLib,
 * and X11 (/usr/bin/Xorg).
 */

#include <gtk/gtk.h>
#include <gdk/gdkx.h>
#include <cairo-xlib.h>
#include <X11/Xlib.h>
#include <stdlib.h>
#include <string.h>

#define GTK_MAX_CHILDREN 16

enum gtk_kind {
    GTK_KIND_WINDOW = 1,
    GTK_KIND_BOX    = 2,
    GTK_KIND_LABEL  = 3,
    GTK_KIND_BUTTON = 4
};

struct _GdkDisplay {
    Display *xdisplay;
};

struct _GtkWidget {
    enum gtk_kind kind;
    int width;
    int height;
    int x;
    int y;
    int orientation;
    int spacing;
    int border_width;
    char text[64];
    Window xwin;
    GtkWidget *children[GTK_MAX_CHILDREN];
    int nchildren;
    void (*on_clicked)(GtkWidget *, gpointer);
    gpointer clicked_data;
    void (*on_destroy)(GtkWidget *, gpointer);
    gpointer destroy_data;
};

static GdkDisplay default_gdk_dpy;
static GtkWidget *active_windows[8];
static int nactive_windows = 0;
static int gtk_running = 0;

void gtk_init(int *argc, char ***argv)
{
    (void)argc;
    (void)argv;
    if (default_gdk_dpy.xdisplay == NULL)
        default_gdk_dpy.xdisplay = XOpenDisplay(":0");
}

GdkDisplay *gdk_display_get_default(void)
{
    return (default_gdk_dpy.xdisplay != NULL) ? &default_gdk_dpy : NULL;
}

Display *gdk_x11_display_get_xdisplay(GdkDisplay *display)
{
    return (display != NULL) ? display->xdisplay : NULL;
}

static GtkWidget *alloc_widget(enum gtk_kind kind)
{
    GtkWidget *w = (GtkWidget *)calloc(1, sizeof(GtkWidget));
    if (w != NULL)
        w->kind = kind;
    return w;
}

GtkWidget *gtk_window_new(GtkWindowType type)
{
    GtkWidget *w = alloc_widget(GTK_KIND_WINDOW);
    (void)type;
    if (w != NULL) {
        w->width = 480;
        w->height = 320;
        if (nactive_windows < 8)
            active_windows[nactive_windows++] = w;
    }
    return w;
}

void gtk_window_set_title(GtkWindow *window, const gchar *title)
{
    GtkWidget *w = (GtkWidget *)window;
    if (w != NULL && title != NULL) {
        strncpy(w->text, title, sizeof(w->text) - 1U);
        w->text[sizeof(w->text) - 1U] = '\0';
    }
}

void gtk_window_set_default_size(GtkWindow *window, gint width, gint height)
{
    GtkWidget *w = (GtkWidget *)window;
    if (w != NULL) {
        w->width = width;
        w->height = height;
    }
}

GtkWidget *gtk_box_new(GtkOrientation orientation, gint spacing)
{
    GtkWidget *w = alloc_widget(GTK_KIND_BOX);
    if (w != NULL) {
        w->orientation = (int)orientation;
        w->spacing = spacing;
    }
    return w;
}

void gtk_box_pack_start(GtkBox *box, GtkWidget *child,
                        gboolean expand, gboolean fill, guint padding)
{
    GtkWidget *b = (GtkWidget *)box;
    (void)expand;
    (void)fill;
    (void)padding;
    if (b != NULL && child != NULL && b->nchildren < GTK_MAX_CHILDREN)
        b->children[b->nchildren++] = child;
}

void gtk_container_add(GtkContainer *container, GtkWidget *widget)
{
    GtkWidget *c = (GtkWidget *)container;
    if (c != NULL && widget != NULL && c->nchildren < GTK_MAX_CHILDREN)
        c->children[c->nchildren++] = widget;
}

void gtk_container_set_border_width(GtkContainer *container, guint border_width)
{
    GtkWidget *c = (GtkWidget *)container;
    if (c != NULL)
        c->border_width = (int)border_width;
}

GtkWidget *gtk_label_new(const gchar *str)
{
    GtkWidget *w = alloc_widget(GTK_KIND_LABEL);
    if (w != NULL && str != NULL) {
        strncpy(w->text, str, sizeof(w->text) - 1U);
        w->text[sizeof(w->text) - 1U] = '\0';
    }
    return w;
}

void gtk_label_set_text(GtkWidget *label, const gchar *str)
{
    if (label != NULL && str != NULL) {
        strncpy(label->text, str, sizeof(label->text) - 1U);
        label->text[sizeof(label->text) - 1U] = '\0';
    }
}

GtkWidget *gtk_button_new_with_label(const gchar *label)
{
    GtkWidget *w = alloc_widget(GTK_KIND_BUTTON);
    if (w != NULL && label != NULL) {
        strncpy(w->text, label, sizeof(w->text) - 1U);
        w->text[sizeof(w->text) - 1U] = '\0';
    }
    return w;
}

unsigned long g_signal_connect_data(gpointer instance,
                                    const gchar *detailed_signal,
                                    GCallback c_handler,
                                    gpointer data,
                                    gpointer destroy_data,
                                    int connect_flags)
{
    GtkWidget *w = (GtkWidget *)instance;
    (void)destroy_data;
    (void)connect_flags;
    if (w == NULL || detailed_signal == NULL || c_handler == NULL)
        return 0UL;
    if (strcmp(detailed_signal, "clicked") == 0) {
        w->on_clicked = (void (*)(GtkWidget *, gpointer))c_handler;
        w->clicked_data = data;
    } else if (strcmp(detailed_signal, "destroy") == 0) {
        w->on_destroy = (void (*)(GtkWidget *, gpointer))c_handler;
        w->destroy_data = data;
    }
    return 1UL;
}

static void layout_and_draw(GtkWidget *w, cairo_t *cr, int x, int y, int avail_w)
{
    int i;
    if (w == NULL)
        return;
    w->x = x;
    w->y = y;
    if (w->kind == GTK_KIND_WINDOW) {
        int pad = w->border_width ? w->border_width : 12;
        cairo_set_source_rgb(cr, 0.16, 0.19, 0.24);
        cairo_rectangle(cr, 0.0, 0.0, (double)w->width, (double)w->height);
        cairo_fill(cr);
        for (i = 0; i < w->nchildren; i++)
            layout_and_draw(w->children[i], cr, pad, pad, w->width - 2 * pad);
    } else if (w->kind == GTK_KIND_BOX) {
        int cx = x;
        int cy = y;
        for (i = 0; i < w->nchildren; i++) {
            layout_and_draw(w->children[i], cr, cx, cy, avail_w);
            if (w->orientation == GTK_ORIENTATION_VERTICAL)
                cy += 36 + w->spacing;
            else
                cx += 130 + w->spacing;
        }
    } else if (w->kind == GTK_KIND_LABEL) {
        PangoLayout *pl = pango_cairo_create_layout(cr);
        cairo_set_source_rgb(cr, 0.92, 0.94, 0.97);
        cairo_move_to(cr, (double)x + 4.0, (double)y + 20.0);
        pango_layout_set_text(pl, w->text, -1);
        pango_cairo_show_layout(cr, pl);
        free(pl);
    } else if (w->kind == GTK_KIND_BUTTON) {
        PangoLayout *pl = pango_cairo_create_layout(cr);
        w->width = 140;
        w->height = 28;
        cairo_set_source_rgb(cr, 0.24, 0.45, 0.68);
        cairo_rectangle(cr, (double)x, (double)y, (double)w->width, (double)w->height);
        cairo_fill(cr);
        cairo_set_source_rgb(cr, 0.85, 0.90, 0.96);
        cairo_rectangle(cr, (double)x, (double)y, (double)w->width, (double)w->height);
        cairo_stroke(cr);
        cairo_move_to(cr, (double)x + 12.0, (double)y + 18.0);
        pango_layout_set_text(pl, w->text, -1);
        pango_cairo_show_layout(cr, pl);
        free(pl);
    }
}

static void render_window(GtkWidget *win)
{
    Display *dpy = default_gdk_dpy.xdisplay;
    cairo_surface_t *surf;
    cairo_t *cr;
    if (dpy == NULL || win == NULL || win->xwin == None)
        return;
    surf = cairo_xlib_surface_create(dpy, win->xwin, NULL, win->width, win->height);
    cr = cairo_create(surf);
    layout_and_draw(win, cr, 0, 0, win->width);
    cairo_surface_flush(surf);
    cairo_destroy(cr);
    cairo_surface_destroy(surf);
}

void gtk_widget_show_all(GtkWidget *widget)
{
    Display *dpy = default_gdk_dpy.xdisplay;
    if (widget == NULL || dpy == NULL)
        return;
    if (widget->kind == GTK_KIND_WINDOW && widget->xwin == None) {
        widget->xwin = XCreateSimpleWindow(dpy, XRootWindow(dpy, 0),
                                           100, 80,
                                           (unsigned int)widget->width,
                                           (unsigned int)widget->height,
                                           2, XWhitePixel(dpy, 0), 0x0028303dU);
        if (widget->text[0])
            XStoreName(dpy, widget->xwin, widget->text);
        XSelectInput(dpy, widget->xwin, ExposureMask | ButtonPressMask);
        XMapWindow(dpy, widget->xwin);
    }
    render_window(widget);
}

void gtk_widget_destroy(GtkWidget *widget)
{
    Display *dpy = default_gdk_dpy.xdisplay;
    int i;
    if (widget == NULL)
        return;
    if (widget->on_destroy != NULL)
        widget->on_destroy(widget, widget->destroy_data);
    if (widget->kind == GTK_KIND_WINDOW && widget->xwin != None && dpy != NULL) {
        XDestroyWindow(dpy, widget->xwin);
        widget->xwin = None;
    }
    for (i = 0; i < nactive_windows; i++) {
        if (active_windows[i] == widget)
            active_windows[i] = NULL;
    }
}

void gtk_main(void)
{
    Display *dpy = default_gdk_dpy.xdisplay;
    XEvent ev;
    gtk_running = 1;
    while (gtk_running && dpy != NULL) {
        if (XPending(dpy) > 0) {
            if (XNextEvent(dpy, &ev) != 0)
                break;
            if (ev.type == Expose) {
                int i;
                for (i = 0; i < nactive_windows; i++) {
                    if (active_windows[i] != NULL &&
                        active_windows[i]->xwin == ev.xany.window) {
                        render_window(active_windows[i]);
                    }
                }
            }
        } else {
            break;
        }
    }
}

void gtk_main_quit(void)
{
    gtk_running = 0;
}
