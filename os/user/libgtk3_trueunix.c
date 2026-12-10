/* ReUnix project code; not part of original Research Unix V7. */
/*
 * True Unix GTK+ 3 / GDK 3 runtime library backed by Cairo, Pango, GLib,
 * and X11 (/usr/bin/Xorg).
 */

#include <gtk/gtk.h>
#include <gdk/gdkx.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <cairo-xlib.h>
#include <X11/Xlib.h>
#include <stdlib.h>
#include <string.h>

struct _GdkDisplay {
    Display *xdisplay;
};

static GdkDisplay default_gdk_dpy;
static GtkWidget *active_windows[8];
static int nactive_windows = 0;
static int gtk_running = 0;

/* ---- GTK base type hierarchy ---- */

static void gtk_widget_default_destroy(GtkWidget *widget)
{
    (void)widget;
}

static void gtk_widget_default_get_preferred_width(GtkWidget *widget, gint *minimum, gint *natural)
{
    if (minimum != NULL) *minimum = widget != NULL ? widget->width : 0;
    if (natural != NULL) *natural = widget != NULL ? widget->width : 0;
}

static void gtk_widget_default_get_preferred_height(GtkWidget *widget, gint *minimum, gint *natural)
{
    if (minimum != NULL) *minimum = widget != NULL ? widget->height : 0;
    if (natural != NULL) *natural = widget != NULL ? widget->height : 0;
}

static void gtk_widget_default_get_preferred_height_for_width(GtkWidget *widget, gint width,
                                                              gint *minimum, gint *natural)
{
    (void)width;
    gtk_widget_default_get_preferred_height(widget, minimum, natural);
}

static void gtk_widget_default_size_allocate(GtkWidget *widget, GtkAllocation *allocation)
{
    if (widget == NULL || allocation == NULL)
        return;
    widget->x = allocation->x;
    widget->y = allocation->y;
    widget->width = allocation->width;
    widget->height = allocation->height;
}

static void gtk_widget_base_class_init(gpointer klass)
{
    GtkWidgetClass *widget_class = (GtkWidgetClass *)klass;
    widget_class->destroy = gtk_widget_default_destroy;
    widget_class->get_preferred_width = gtk_widget_default_get_preferred_width;
    widget_class->get_preferred_height = gtk_widget_default_get_preferred_height;
    widget_class->get_preferred_height_for_width = gtk_widget_default_get_preferred_height_for_width;
    widget_class->size_allocate = gtk_widget_default_size_allocate;
}

GType gtk_widget_get_type_base(void)
{
    static GType type = 0;
    if (type == 0) {
        static const GTypeInfo info = {
            sizeof(GtkWidget), sizeof(GtkWidgetClass), 0,
            gtk_widget_base_class_init, NULL
        };
        type = g_type_register_static(G_TYPE_OBJECT, "GtkWidgetBase", &info, 0);
    }
    return type;
}

GType gtk_container_get_type_base(void)
{
    static GType type = 0;
    if (type == 0) {
        static const GTypeInfo info = {
            sizeof(GtkWidget), sizeof(GtkContainerClass), 0,
            gtk_widget_base_class_init, NULL
        };
        type = g_type_register_static(gtk_widget_get_type_base(), "GtkContainerBase", &info, 0);
    }
    return type;
}

GType gtk_menu_item_get_type_base(void)
{
    static GType type = 0;
    if (type == 0) {
        static const GTypeInfo info = {
            sizeof(GtkWidget), sizeof(GtkMenuItemClass), 0,
            gtk_widget_base_class_init, NULL
        };
        type = g_type_register_static(gtk_container_get_type_base(), "GtkMenuItemBase", &info, 0);
    }
    return type;
}

GType gtk_menu_bar_get_type_base(void)
{
    static GType type = 0;
    if (type == 0) {
        static const GTypeInfo info = {
            sizeof(GtkWidget), sizeof(GtkContainerClass), 0,
            gtk_widget_base_class_init, NULL
        };
        type = g_type_register_static(gtk_container_get_type_base(), "GtkMenuBarBase", &info, 0);
    }
    return type;
}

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

static void ensure_gtk_signals(void)
{
    static int done = 0;
    if (done)
        return;
    done = 1;
    g_signal_new("destroy", G_TYPE_OBJECT, 0, 0, NULL, NULL, NULL, G_TYPE_NONE, 0);
    g_signal_new("clicked", G_TYPE_OBJECT, 0, 0, NULL, NULL, NULL, G_TYPE_NONE, 0);
}

static GtkWidget *alloc_widget(GtkWidgetKind kind)
{
    GtkWidget *w = (GtkWidget *)calloc(1, sizeof(GtkWidget));
    ensure_gtk_signals();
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
    g_signal_emit_by_name(widget, "destroy");
    g_signal_handlers_disconnect_all(widget);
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

/* ---- GDK screen / RGBA / geometry subset ---- */

struct _GdkScreen {
    GdkDisplay *display;
    int width;
    int height;
};

struct _GdkAppLaunchContext {
    gsize g_type;
    guint ref_count;
};

struct _GtkIconTheme { int unused; };
struct _GtkIconInfo { gchar *filename; };
struct _GtkStyleContext { int unused; };
struct _GtkSettings { int unused; };

static GdkScreen default_screen;

GdkScreen *gdk_screen_get_default(void)
{
    if (default_screen.display == NULL) {
        default_screen.display = &default_gdk_dpy;
        default_screen.width = 1024;
        default_screen.height = 768;
    }
    return &default_screen;
}

GdkDisplay *gdk_screen_get_display(GdkScreen *screen)
{
    return screen != NULL ? screen->display : &default_gdk_dpy;
}

gint gdk_screen_get_width(GdkScreen *screen)
{
    return screen != NULL ? screen->width : 1024;
}

gint gdk_screen_get_height(GdkScreen *screen)
{
    return screen != NULL ? screen->height : 768;
}

GdkWindow *gdk_screen_get_root_window(GdkScreen *screen)
{
    (void)screen;
    return NULL;
}

GdkVisual *gdk_screen_get_system_visual(GdkScreen *screen)
{
    (void)screen;
    return NULL;
}

gint gdk_screen_get_number(GdkScreen *screen)
{
    (void)screen;
    return 0;
}

GdkScreen *gdk_display_get_default_screen(GdkDisplay *display)
{
    (void)display;
    return gdk_screen_get_default();
}

GdkAppLaunchContext *gdk_display_get_app_launch_context(GdkDisplay *display)
{
    GdkAppLaunchContext *context = (GdkAppLaunchContext *)calloc(1, sizeof(GdkAppLaunchContext));
    (void)display;
    if (context != NULL) {
        ((GObject *)context)->g_type = G_TYPE_OBJECT;
        ((GObject *)context)->ref_count = 1U;
    }
    return context;
}

const gchar *gdk_display_get_name(GdkDisplay *display)
{
    (void)display;
    return "trueunix:0";
}

void gdk_display_flush(GdkDisplay *display)
{
    if (display != NULL && display->xdisplay != NULL)
        XFlush(display->xdisplay);
}

static gboolean parse_hex(const gchar *s, guint digits, guint *out)
{
    guint value = 0;
    guint i;
    for (i = 0; i < digits; i++) {
        gchar c = s[i];
        guint d;
        if (c >= '0' && c <= '9') d = (guint)(c - '0');
        else if (c >= 'a' && c <= 'f') d = (guint)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') d = (guint)(c - 'A' + 10);
        else return FALSE;
        value = value * 16U + d;
    }
    *out = value;
    return TRUE;
}

gboolean gdk_rgba_parse(GdkRGBA *rgba, const gchar *spec)
{
    guint r, g, b;
    if (rgba == NULL || spec == NULL)
        return FALSE;
    if (spec[0] == '#' && strlen(spec) == 7 && parse_hex(spec + 1, 2, &r) &&
        parse_hex(spec + 3, 2, &g) && parse_hex(spec + 5, 2, &b)) {
        rgba->red = r / 255.0; rgba->green = g / 255.0; rgba->blue = b / 255.0; rgba->alpha = 1.0;
        return TRUE;
    }
    if (strcmp(spec, "white") == 0)      { rgba->red = rgba->green = rgba->blue = rgba->alpha = 1.0; return TRUE; }
    if (strcmp(spec, "black") == 0)      { rgba->red = rgba->green = rgba->blue = 0.0; rgba->alpha = 1.0; return TRUE; }
    if (strcmp(spec, "red") == 0)        { rgba->red = 1.0; rgba->green = rgba->blue = 0.0; rgba->alpha = 1.0; return TRUE; }
    if (strcmp(spec, "green") == 0)      { rgba->red = rgba->blue = 0.0; rgba->green = 1.0; rgba->alpha = 1.0; return TRUE; }
    if (strcmp(spec, "blue") == 0)       { rgba->red = rgba->green = 0.0; rgba->blue = 1.0; rgba->alpha = 1.0; return TRUE; }
    if (strcmp(spec, "gray") == 0 || strcmp(spec, "grey") == 0) {
        rgba->red = rgba->green = rgba->blue = 0.5; rgba->alpha = 1.0; return TRUE;
    }
    rgba->red = rgba->green = rgba->blue = rgba->alpha = 0.0;
    return FALSE;
}

gchar *gdk_rgba_to_string(const GdkRGBA *rgba)
{
    gchar buf[64];
    if (rgba == NULL)
        return g_strdup("rgb(0,0,0)");
    g_snprintf(buf, sizeof(buf), "rgb(%d,%d,%d)",
               (int)(rgba->red * 255.0), (int)(rgba->green * 255.0), (int)(rgba->blue * 255.0));
    return g_strdup(buf);
}

gboolean gdk_rgba_equal(gconstpointer p1, gconstpointer p2)
{
    const GdkRGBA *a = (const GdkRGBA *)p1;
    const GdkRGBA *b = (const GdkRGBA *)p2;
    return a != NULL && b != NULL &&
           a->red == b->red && a->green == b->green &&
           a->blue == b->blue && a->alpha == b->alpha;
}

gboolean gdk_rectangle_intersect(const GdkRectangle *src1, const GdkRectangle *src2,
                                 GdkRectangle *dest)
{
    gint x1, y1, x2, y2;
    GdkRectangle out;
    if (src1 == NULL || src2 == NULL)
        return FALSE;
    x1 = MAX(src1->x, src2->x);
    y1 = MAX(src1->y, src2->y);
    x2 = MIN(src1->x + src1->width, src2->x + src2->width);
    y2 = MIN(src1->y + src1->height, src2->y + src2->height);
    if (x2 <= x1 || y2 <= y1)
        return FALSE;
    out.x = x1; out.y = y1;
    out.width = x2 - x1; out.height = y2 - y1;
    if (dest != NULL)
        *dest = out;
    return TRUE;
}

void gdk_cairo_set_source_rgba(cairo_t *cr, const GdkRGBA *rgba)
{
    if (cr == NULL || rgba == NULL)
        return;
    cairo_set_source_rgba(cr, rgba->red, rgba->green, rgba->blue, rgba->alpha);
}

GdkAtom gdk_atom_intern_static_string(const gchar *atom_name)
{
    return (GdkAtom)g_str_hash(atom_name);
}

/* ---- GTK subset ---- */

GtkIconTheme *gtk_icon_theme_get_default(void)
{
    static GtkIconTheme theme;
    return &theme;
}

GtkIconInfo *gtk_icon_theme_lookup_icon(GtkIconTheme *icon_theme, const gchar *icon_name,
                                       gint size, gint flags)
{
    GtkIconInfo *info;
    (void)icon_theme;
    (void)size;
    (void)flags;
    info = (GtkIconInfo *)calloc(1, sizeof(GtkIconInfo));
    if (info != NULL)
        info->filename = g_strdup_printf("/usr/share/icons/%s.png", icon_name);
    return info;
}

gchar *gtk_icon_info_get_filename(GtkIconInfo *icon_info)
{
    return icon_info != NULL ? icon_info->filename : NULL;
}

GtkStyleContext *gtk_widget_get_style_context(GtkWidget *widget)
{
    static GtkStyleContext context;
    (void)widget;
    return &context;
}

void gtk_style_context_get(GtkStyleContext *context, GtkStateFlags state, ...)
{
    va_list args;
    const gchar *prop;
    (void)context;
    (void)state;
    va_start(args, state);
    prop = va_arg(args, const gchar *);
    while (prop != NULL) {
        if (strcmp(prop, "background-color") == 0) {
            GdkRGBA *color = va_arg(args, GdkRGBA *);
            if (color != NULL) {
                color->red = 0.93; color->green = 0.93; color->blue = 0.93; color->alpha = 1.0;
            }
        } else {
            (void)va_arg(args, gpointer);
        }
        prop = va_arg(args, const gchar *);
    }
    va_end(args);
}

GdkScreen *gtk_widget_get_screen(GtkWidget *widget)
{
    (void)widget;
    return gdk_screen_get_default();
}

GdkDisplay *gtk_widget_get_display(GtkWidget *widget)
{
    (void)widget;
    return &default_gdk_dpy;
}

GtkSettings *gtk_widget_get_settings(GtkWidget *widget)
{
    static GtkSettings settings;
    (void)widget;
    return &settings;
}

gboolean gtk_show_uri_on_window(GtkWindow *parent, const gchar *uri,
                                guint32 timestamp, GError **error)
{
    (void)parent;
    (void)uri;
    (void)timestamp;
    if (error != NULL)
        g_set_error_literal(error, 1U, 4, "Cannot show URI: no handler available");
    return FALSE;
}

GdkWindow *gdk_get_default_root_window(void)
{
    return NULL;
}

cairo_surface_t *gdk_window_create_similar_surface(GdkWindow *window, cairo_content_t content,
                                                   gint width, gint height)
{
    (void)window;
    return cairo_surface_create_similar(NULL, content, width, height);
}

struct _GtkCssProvider { int unused; };
struct _GtkStyleProvider { int unused; };

GtkCssProvider *gtk_css_provider_new(void)
{
    return (GtkCssProvider *)calloc(1, sizeof(GtkCssProvider));
}

void gtk_css_provider_load_from_data(GtkCssProvider *css_provider, const gchar *data,
                                    gssize length, GError **error)
{
    (void)css_provider;
    (void)data;
    (void)length;
    (void)error;
}

GtkStyleContext *gtk_style_context_new(void)
{
    return (GtkStyleContext *)calloc(1, sizeof(GtkStyleContext));
}

void gtk_style_context_add_provider(GtkStyleContext *context, GtkStyleProvider *provider,
                                   guint priority)
{
    (void)context;
    (void)provider;
    (void)priority;
}

GdkDisplay *gdk_monitor_get_display(GdkMonitor *monitor)
{
    (void)monitor;
    return &default_gdk_dpy;
}

GdkScreen *gdk_window_get_screen(GdkWindow *window)
{
    (void)window;
    return gdk_screen_get_default();
}

/* ---- GDK X11 / monitor / window subset ---- */

static GdkMonitor default_monitor = { &default_gdk_dpy, { 0, 0, 1024, 768 } };

Atom gdk_x11_get_xatom_by_name(const gchar *atom_name)
{
    Atom h = 5381U;
    const gchar *p = atom_name;
    while (p != NULL && *p != '\0')
        h = (Atom)((h << 5) + h + (unsigned char)*p++);
    return h;
}

int gdk_x11_screen_get_screen_number(GdkScreen *screen)
{
    (void)screen;
    return 0;
}

Screen *gdk_x11_screen_get_xscreen(GdkScreen *screen)
{
    static Screen xscreen = { NULL, 1024, 768, 24 };
    xscreen.display = gdk_x11_display_get_xdisplay(gdk_screen_get_display(screen));
    return &xscreen;
}

int gdk_x11_display_error_trap_push(GdkDisplay *display)
{
    (void)display;
    return 0;
}

int gdk_x11_display_error_trap_pop(GdkDisplay *display)
{
    (void)display;
    return 0;
}

int gdk_x11_display_error_trap_pop_ignored(GdkDisplay *display)
{
    (void)display;
    return 0;
}

void gdk_x11_display_grab(GdkDisplay *display)
{
    (void)display;
}

void gdk_x11_display_ungrab(GdkDisplay *display)
{
    (void)display;
}

guint32 gdk_x11_get_server_time(GdkWindow *window)
{
    (void)window;
    return 0;
}

guint32 gdk_x11_display_get_user_time(GdkDisplay *display)
{
    (void)display;
    return 0;
}

Window gdk_x11_window_get_xid(GdkWindow *window)
{
    return window != NULL ? (Window)window->xid : 0;
}

gint gdk_display_get_n_monitors(GdkDisplay *display)
{
    (void)display;
    return 1;
}

GdkMonitor *gdk_display_get_monitor(GdkDisplay *display, gint monitor_num)
{
    (void)display;
    (void)monitor_num;
    return &default_monitor;
}

void gdk_monitor_get_geometry(GdkMonitor *monitor, GdkRectangle *geometry)
{
    if (geometry == NULL)
        return;
    *geometry = monitor != NULL ? monitor->geometry : default_monitor.geometry;
}

void gdk_cairo_set_source_pixbuf(cairo_t *cr, const GdkPixbuf *pixbuf,
                                gdouble pixbuf_x, gdouble pixbuf_y)
{
    const guchar *pixels;
    (void)pixbuf_x;
    (void)pixbuf_y;
    if (cr == NULL || pixbuf == NULL)
        return;
    pixels = gdk_pixbuf_get_pixels(pixbuf);
    if (pixels == NULL || gdk_pixbuf_get_width(pixbuf) < 1 || gdk_pixbuf_get_height(pixbuf) < 1)
        return;
    if (gdk_pixbuf_get_has_alpha(pixbuf))
        cairo_set_source_rgba(cr, pixels[0] / 255.0, pixels[1] / 255.0,
                             pixels[2] / 255.0, pixels[3] / 255.0);
    else
        cairo_set_source_rgb(cr, pixels[0] / 255.0, pixels[1] / 255.0, pixels[2] / 255.0);
}

GdkWindowType gdk_window_get_window_type(GdkWindow *window)
{
    return window != NULL ? window->type : GDK_WINDOW_FOREIGN;
}

gint gdk_window_get_width(GdkWindow *window)
{
    return window != NULL ? window->width : 0;
}

gint gdk_window_get_height(GdkWindow *window)
{
    return window != NULL ? window->height : 0;
}

cairo_region_t *gdk_window_get_visible_region(GdkWindow *window)
{
    cairo_rectangle_int_t rect;
    rect.x = 0;
    rect.y = 0;
    rect.width = window != NULL ? window->width : 1024;
    rect.height = window != NULL ? window->height : 768;
    return cairo_region_create_rectangle(&rect);
}

GdkDrawingContext *gdk_window_begin_draw_frame(GdkWindow *window,
                                              const cairo_region_t *region)
{
    GdkDrawingContext *context = (GdkDrawingContext *)calloc(1, sizeof(GdkDrawingContext));
    cairo_surface_t *surface;
    (void)region;
    if (context == NULL)
        return NULL;
    surface = cairo_surface_create_similar(NULL, CAIRO_CONTENT_COLOR_ALPHA,
                                          window != NULL ? window->width : 1024,
                                          window != NULL ? window->height : 768);
    context->cr = cairo_create(surface);
    return context;
}

cairo_t *gdk_drawing_context_get_cairo_context(GdkDrawingContext *context)
{
    return context != NULL ? context->cr : NULL;
}

void gdk_window_end_draw_frame(GdkWindow *window, GdkDrawingContext *context)
{
    (void)window;
    if (context != NULL) {
        if (context->cr != NULL)
            cairo_destroy(context->cr);
        free(context);
    }
}

GtkSettings *gtk_settings_get_for_screen(GdkScreen *screen)
{
    static GtkSettings settings;
    (void)screen;
    return &settings;
}

void gtk_widget_queue_draw(GtkWidget *widget)
{
    (void)widget;
}

GdkDisplay *gdk_window_get_display(GdkWindow *window)
{
    (void)window;
    return &default_gdk_dpy;
}

void gtk_widget_realize(GtkWidget *widget)
{
    (void)widget;
}

GdkWindow *gtk_widget_get_window(GtkWidget *widget)
{
    static GdkWindow fake;
    if (widget == NULL)
        return NULL;
    fake.xid = (gulong)widget->xwin;
    fake.width = widget->width;
    fake.height = widget->height;
    fake.type = GDK_WINDOW_TOPLEVEL;
    fake.screen = gdk_screen_get_default();
    return &fake;
}

GdkFilterReturn gdk_window_add_filter(GdkWindow *window, GdkFilterFunc function, gpointer data)
{
    (void)window;
    (void)function;
    (void)data;
    return GDK_FILTER_CONTINUE;
}

GdkFilterReturn gdk_window_remove_filter(GdkWindow *window, GdkFilterFunc function, gpointer data)
{
    (void)window;
    (void)function;
    (void)data;
    return GDK_FILTER_CONTINUE;
}

guint gdk_window_get_events(GdkWindow *window)
{
    (void)window;
    return 0;
}

void gdk_window_set_events(GdkWindow *window, guint event_mask)
{
    (void)window;
    (void)event_mask;
}

void gtk_widget_get_allocation(GtkWidget *widget, GtkAllocation *allocation)
{
    if (allocation == NULL)
        return;
    allocation->x = widget != NULL ? widget->x : 0;
    allocation->y = widget != NULL ? widget->y : 0;
    allocation->width = widget != NULL ? widget->width : 0;
    allocation->height = widget != NULL ? widget->height : 0;
}

GdkMonitor *gdk_display_get_monitor_at_point(GdkDisplay *display, gint x, gint y)
{
    (void)display;
    (void)x;
    (void)y;
    return &default_monitor;
}

void gtk_window_move(GtkWindow *window, gint x, gint y)
{
    GtkWidget *widget = (GtkWidget *)window;
    if (widget == NULL)
        return;
    widget->x = x;
    widget->y = y;
}

void gtk_hsv_to_rgb(gdouble h, gdouble s, gdouble v, gdouble *r, gdouble *g, gdouble *b)
{
    gdouble i, f, p, q, t;
    if (r == NULL || g == NULL || b == NULL)
        return;
    if (s == 0.0) {
        *r = *g = *b = v;
        return;
    }
    h = h * 6.0;
    i = (gdouble)(int)h;
    f = h - i;
    p = v * (1.0 - s);
    q = v * (1.0 - s * f);
    t = v * (1.0 - s * (1.0 - f));
    switch (((int)i) % 6) {
    case 0: *r = v; *g = t; *b = p; break;
    case 1: *r = q; *g = v; *b = p; break;
    case 2: *r = p; *g = v; *b = t; break;
    case 3: *r = p; *g = q; *b = v; break;
    case 4: *r = t; *g = p; *b = v; break;
    default: *r = v; *g = p; *b = q; break;
    }
}

void gtk_label_set_markup(GtkWidget *label, const gchar *str)
{
    gtk_label_set_text(label, str);
}

void gtk_widget_set_app_paintable(GtkWidget *widget, gboolean app_paintable)
{
    (void)widget;
    (void)app_paintable;
}

gboolean gtk_widget_get_visible(GtkWidget *widget)
{
    return widget != NULL;
}

GtkWidget *gtk_widget_get_parent(GtkWidget *widget)
{
    (void)widget;
    return NULL;
}

void gtk_widget_set_parent(GtkWidget *widget, GtkWidget *parent)
{
    if (widget == NULL || parent == NULL)
        return;
    if (parent->nchildren < GTK_MAX_CHILDREN)
        parent->children[parent->nchildren++] = widget;
}

void gtk_widget_unparent(GtkWidget *widget)
{
    (void)widget;
}

void gtk_widget_get_preferred_size(GtkWidget *widget, GtkRequisition *minimum_size,
                                   GtkRequisition *natural_size)
{
    if (minimum_size != NULL) {
        minimum_size->width = widget != NULL ? widget->width : 0;
        minimum_size->height = widget != NULL ? widget->height : 0;
    }
    if (natural_size != NULL) {
        natural_size->width = widget != NULL ? widget->width : 0;
        natural_size->height = widget != NULL ? widget->height : 0;
    }
}

void gtk_widget_get_preferred_width(GtkWidget *widget, gint *minimum, gint *natural)
{
    GtkWidgetClass *klass = (GtkWidgetClass *)g_type_class_ref(GTK_TYPE_WIDGET);
    if (klass != NULL && klass->get_preferred_width != NULL)
        klass->get_preferred_width(widget, minimum, natural);
}

void gtk_widget_size_allocate(GtkWidget *widget, GtkAllocation *allocation)
{
    GtkWidgetClass *klass = (GtkWidgetClass *)g_type_class_ref(GTK_TYPE_WIDGET);
    if (klass != NULL && klass->size_allocate != NULL)
        klass->size_allocate(widget, allocation);
}

void gtk_widget_queue_resize(GtkWidget *widget)
{
    (void)widget;
}

GtkTextDirection gtk_widget_get_direction(GtkWidget *widget)
{
    (void)widget;
    return GTK_TEXT_DIR_LTR;
}

void gtk_widget_style_get(GtkWidget *widget, const gchar *first_property_name, ...)
{
    (void)widget;
    (void)first_property_name;
}

void gtk_container_remove(GtkContainer *container, GtkWidget *widget)
{
    GtkWidget *w = (GtkWidget *)container;
    int i;
    if (w == NULL || widget == NULL)
        return;
    for (i = 0; i < w->nchildren; i++) {
        if (w->children[i] == widget) {
            int j;
            for (j = i; j + 1 < w->nchildren; j++)
                w->children[j] = w->children[j + 1];
            w->nchildren--;
            return;
        }
    }
}

GtkPackDirection gtk_menu_bar_get_child_pack_direction(GtkMenuBar *menu_bar)
{
    (void)menu_bar;
    return GTK_PACK_DIRECTION_LTR;
}

void gtk_menu_item_toggle_size_request(GtkMenuItem *menu_item, gint *request)
{
    (void)menu_item;
    if (request != NULL)
        *request = 0;
}

GtkStateFlags gtk_style_context_get_state(GtkStyleContext *context)
{
    (void)context;
    return GTK_STATE_FLAG_NORMAL;
}

void gtk_style_context_get_padding(GtkStyleContext *context, GtkStateFlags state,
                                  GtkBorder *padding)
{
    (void)context;
    (void)state;
    if (padding != NULL) {
        padding->left = 0;
        padding->right = 0;
        padding->top = 0;
        padding->bottom = 0;
    }
}

void gtk_image_set_pixel_size(GtkWidget *image, gint pixel_size)
{
    (void)image;
    (void)pixel_size;
}

/* ---- extended GTK subset ---- */

GType gtk_dialog_get_type_base(void)
{
    static GType type = 0;
    if (type == 0) {
        static const GTypeInfo info = {
            sizeof(GtkWidget), sizeof(GtkDialogClass), 0,
            gtk_widget_base_class_init, NULL
        };
        type = g_type_register_static(gtk_widget_get_type_base(), "GtkDialogBase", &info, 0);
    }
    return type;
}

GType gtk_box_get_type_base(void)
{
    static GType type = 0;
    if (type == 0) {
        static const GTypeInfo info = {
            sizeof(GtkWidget), sizeof(GtkBoxClass), 0,
            gtk_widget_base_class_init, NULL
        };
        type = g_type_register_static(gtk_container_get_type_base(), "GtkBoxBase", &info, 0);
    }
    return type;
}

GtkWidget *gtk_dialog_get_content_area(GtkDialog *dialog)
{
    return (GtkWidget *)dialog;
}

gint gtk_dialog_run(GtkDialog *dialog)
{
    (void)dialog;
    return GTK_RESPONSE_OK;
}

void gtk_dialog_add_action_widget(GtkDialog *dialog, GtkWidget *child, gint response_id)
{
    (void)response_id;
    gtk_container_add((GtkContainer *)dialog, child);
}

GtkWidget *gtk_button_new_with_mnemonic(const gchar *label)
{
    return gtk_button_new_with_label(label);
}

void gtk_button_set_image(GtkButton *button, GtkWidget *image)
{
    (void)button;
    (void)image;
}

GtkWidget *gtk_image_new_from_icon_name(const gchar *icon_name, GtkIconSize size)
{
    GtkWidget *w = alloc_widget(GTK_KIND_LABEL);
    (void)size;
    if (w != NULL && icon_name != NULL) {
        strncpy(w->text, icon_name, sizeof(w->text) - 1U);
        w->text[sizeof(w->text) - 1U] = '\0';
    }
    return w;
}

gint gtk_widget_get_allocated_width(GtkWidget *widget)
{
    return widget != NULL ? widget->width : 0;
}

gint gtk_widget_get_allocated_height(GtkWidget *widget)
{
    return widget != NULL ? widget->height : 0;
}

void gtk_widget_grab_focus(GtkWidget *widget)
{
    (void)widget;
}

void gtk_style_context_add_class(GtkStyleContext *context, const gchar *class_name)
{
    (void)context;
    (void)class_name;
}

void gtk_render_focus(GtkStyleContext *context, cairo_t *cr, gdouble x, gdouble y,
                     gdouble width, gdouble height)
{
    (void)context;
    (void)cr;
    (void)x;
    (void)y;
    (void)width;
    (void)height;
}

GtkBindingSet *gtk_binding_set_by_class(gpointer object_class)
{
    (void)object_class;
    return NULL;
}

void gtk_binding_entry_add_signal(GtkBindingSet *binding_set, guint keyval, gint modifiers,
                                 const gchar *signal_name, guint n_args, ...)
{
    (void)binding_set;
    (void)keyval;
    (void)modifiers;
    (void)signal_name;
    (void)n_args;
}

GdkDevice *gdk_event_get_device(const GdkEvent *event)
{
    (void)event;
    return NULL;
}

GdkSeat *gdk_device_get_seat(GdkDevice *device)
{
    (void)device;
    return NULL;
}

const gchar *gdk_monitor_get_model(GdkMonitor *monitor)
{
    (void)monitor;
    return "True Unix Monitor";
}

const gchar *gdk_monitor_get_manufacturer(GdkMonitor *monitor)
{
    (void)monitor;
    return "True Unix";
}

void gdk_window_set_user_data(GdkWindow *window, gpointer user_data)
{
    (void)window;
    (void)user_data;
}

GdkWindow *gdk_window_new(GdkWindow *parent, GdkWindowAttr *attributes, gint attributes_mask)
{
    static GdkWindow window;
    (void)parent;
    (void)attributes_mask;
    window.xid = 1;
    window.type = attributes != NULL ? attributes->window_type : GDK_WINDOW_CHILD;
    window.width = attributes != NULL ? attributes->width : 1024;
    window.height = attributes != NULL ? attributes->height : 768;
    window.screen = gdk_screen_get_default();
    return &window;
}

void gtk_widget_show(GtkWidget *widget)
{
    (void)widget;
}

void gtk_widget_set_window(GtkWidget *widget, GdkWindow *window)
{
    if (widget != NULL && window != NULL)
        widget->xwin = window->xid;
}

void gtk_widget_set_realized(GtkWidget *widget, gboolean realized)
{
    (void)widget;
    (void)realized;
}

void gtk_widget_set_has_window(GtkWidget *widget, gboolean has_window)
{
    (void)widget;
    (void)has_window;
}

void gtk_widget_set_can_focus(GtkWidget *widget, gboolean can_focus)
{
    (void)widget;
    (void)can_focus;
}

void gtk_widget_set_can_default(GtkWidget *widget, gboolean can_default)
{
    (void)widget;
    (void)can_default;
}

void gtk_widget_set_allocation(GtkWidget *widget, const GtkAllocation *allocation)
{
    if (widget == NULL || allocation == NULL)
        return;
    widget->x = allocation->x;
    widget->y = allocation->y;
    widget->width = allocation->width;
    widget->height = allocation->height;
}

void gtk_window_set_resizable(GtkWindow *window, gboolean resizable)
{
    (void)window;
    (void)resizable;
}
