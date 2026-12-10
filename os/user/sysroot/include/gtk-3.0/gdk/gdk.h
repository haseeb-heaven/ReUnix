/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_GDK_H
#define _TRUEUNIX_GDK_H

#include <glib.h>
#include <glib-object.h>
#include <cairo.h>

typedef struct _GdkDisplay GdkDisplay;
typedef struct _GdkWindow GdkWindow;
typedef struct _GdkScreen GdkScreen;
typedef struct _GdkMonitor GdkMonitor;
typedef struct _GdkVisual GdkVisual;
typedef struct _GdkSeat GdkSeat;
typedef struct _GdkDevice GdkDevice;
typedef struct _GdkCursor GdkCursor;
typedef struct _GdkDrawingContext GdkDrawingContext;
typedef struct _GdkFrameClock GdkFrameClock;
typedef struct _GdkAppLaunchContext GdkAppLaunchContext;
typedef gulong GdkAtom;

typedef struct _GdkPixbuf GdkPixbuf;

typedef struct {
    gdouble red;
    gdouble green;
    gdouble blue;
    gdouble alpha;
} GdkRGBA;

typedef struct {
    gint x;
    gint y;
    gint width;
    gint height;
} GdkRectangle;

typedef enum {
    GDK_NOTHING = -1,
    GDK_DELETE = 0,
    GDK_DESTROY = 1,
    GDK_EXPOSE = 2,
    GDK_MOTION_NOTIFY = 3,
    GDK_BUTTON_PRESS = 4,
    GDK_2BUTTON_PRESS = 5,
    GDK_3BUTTON_PRESS = 6,
    GDK_BUTTON_RELEASE = 7,
    GDK_KEY_PRESS = 8,
    GDK_KEY_RELEASE = 9,
    GDK_FOCUS_CHANGE = 12,
    GDK_CONFIGURE = 22,
    GDK_SCROLL = 31,
    GDK_ENTER_NOTIFY = 10,
    GDK_LEAVE_NOTIFY = 11
} GdkEventType;

typedef enum {
    GDK_WINDOW_ROOT,
    GDK_WINDOW_TOPLEVEL,
    GDK_WINDOW_CHILD,
    GDK_WINDOW_TEMP,
    GDK_WINDOW_FOREIGN
} GdkWindowType;

typedef struct {
    int type;
    GdkWindow *window;
    gint x;
    gint y;
    gint x_root;
    gint y_root;
    guint32 time;
    guint state;
    guint button;
    guint keyval;
} GdkEvent;

typedef GdkEvent GdkEventButton;
typedef GdkEvent GdkEventKey;
typedef GdkEvent GdkEventMotion;
typedef GdkEvent GdkEventGrabBroken;

#define GDK_BUTTON_PRIMARY 1

struct _GdkWindow {
    gulong xid;
    gint width;
    gint height;
    GdkWindowType type;
    GdkScreen *screen;
};

struct _GdkMonitor {
    GdkDisplay *display;
    GdkRectangle geometry;
};

struct _GdkVisual {
    int unused;
};

struct _GdkDrawingContext {
    cairo_t *cr;
};

#define GDK_CURRENT_TIME 0L

#define GDK_IS_SCREEN(obj) ((obj) != NULL)
#define GDK_IS_DISPLAY(obj) ((obj) != NULL)
#define GDK_IS_WINDOW(obj) ((obj) != NULL)

typedef enum {
    GDK_FILTER_CONTINUE,
    GDK_FILTER_TRANSLATE,
    GDK_FILTER_REMOVE
} GdkFilterReturn;

typedef GdkEvent GdkXEvent;
typedef GdkFilterReturn (*GdkFilterFunc)(GdkXEvent *xevent, GdkEvent *event, gpointer data);

GdkFilterReturn gdk_window_add_filter(GdkWindow *window, GdkFilterFunc function, gpointer data);
GdkFilterReturn gdk_window_remove_filter(GdkWindow *window, GdkFilterFunc function, gpointer data);
guint gdk_window_get_events(GdkWindow *window);
void gdk_window_set_events(GdkWindow *window, guint event_mask);

#define GDK_PROPERTY_CHANGE_MASK (1L << 22)
#define GDK_ALL_EVENTS_MASK      0x3FFFFFL
#define GDK_BUTTON_PRESS_MASK    (1L << 8)
#define GDK_BUTTON_RELEASE_MASK  (1L << 9)
#define GDK_POINTER_MOTION_MASK  (1L << 6)
#define GDK_ENTER_NOTIFY_MASK    (1L << 4)
#define GDK_LEAVE_NOTIFY_MASK    (1L << 5)
#define GDK_KEY_PRESS_MASK      (1L << 0)
#define GDK_KEY_RELEASE_MASK    (1L << 1)
#define GDK_EXPOSURE_MASK       (1L << 15)

#define GDK_WA_X 2
#define GDK_WA_Y 4

#define GDK_TYPE_MONITOR ((GType)201)

#define GDK_SEAT_CAPABILITY_ALL_POINTING 0
#define GDK_INPUT_ONLY 2
#define GDK_CROSSHAIR 34

#include <gdk/gdkkeysyms.h>

#define GDK_TYPE_SCREEN ((GType)200)

GdkDisplay *gdk_display_get_default(void);
GdkScreen *gdk_screen_get_default(void);
GdkDisplay *gdk_screen_get_display(GdkScreen *screen);
gint gdk_screen_get_width(GdkScreen *screen);
gint gdk_screen_get_height(GdkScreen *screen);
GdkWindow *gdk_screen_get_root_window(GdkScreen *screen);
GdkVisual *gdk_screen_get_system_visual(GdkScreen *screen);
gint gdk_screen_get_number(GdkScreen *screen);
GdkScreen *gdk_display_get_default_screen(GdkDisplay *display);
GdkAppLaunchContext *gdk_display_get_app_launch_context(GdkDisplay *display);
const gchar *gdk_display_get_name(GdkDisplay *display);
void gdk_display_flush(GdkDisplay *display);
gboolean gdk_rgba_parse(GdkRGBA *rgba, const gchar *spec);
gchar *gdk_rgba_to_string(const GdkRGBA *rgba);
gboolean gdk_rgba_equal(gconstpointer p1, gconstpointer p2);
gboolean gdk_rectangle_intersect(const GdkRectangle *src1, const GdkRectangle *src2,
                                 GdkRectangle *dest);
void gdk_cairo_set_source_rgba(cairo_t *cr, const GdkRGBA *rgba);
GdkAtom gdk_atom_intern_static_string(const gchar *atom_name);

#define GDK_IS_MONITOR(obj) ((obj) != NULL)
GdkDisplay *gdk_monitor_get_display(GdkMonitor *monitor);
GdkScreen *gdk_window_get_screen(GdkWindow *window);

GdkWindow *gdk_get_default_root_window(void);
cairo_surface_t *gdk_window_create_similar_surface(GdkWindow *window, cairo_content_t content,
                                                   gint width, gint height);

GdkDevice *gdk_event_get_device(const GdkEvent *event);
GdkSeat *gdk_device_get_seat(GdkDevice *device);
const gchar *gdk_monitor_get_model(GdkMonitor *monitor);
const gchar *gdk_monitor_get_manufacturer(GdkMonitor *monitor);
void gdk_window_set_user_data(GdkWindow *window, gpointer user_data);

typedef struct {
    gint x, y;
    gint width, height;
    gint class_;
    gint visual;
    gint event_mask;
    gboolean override_redirect;
    GdkWindowType window_type;
} GdkWindowAttr;
GdkWindow *gdk_window_new(GdkWindow *parent, GdkWindowAttr *attributes, gint attributes_mask);

gint gdk_display_get_n_monitors(GdkDisplay *display);
GdkMonitor *gdk_display_get_monitor(GdkDisplay *display, gint monitor_num);
void gdk_monitor_get_geometry(GdkMonitor *monitor, GdkRectangle *geometry);
void gdk_cairo_set_source_pixbuf(cairo_t *cr, const GdkPixbuf *pixbuf,
                                gdouble pixbuf_x, gdouble pixbuf_y);
GdkWindowType gdk_window_get_window_type(GdkWindow *window);
GdkDisplay *gdk_window_get_display(GdkWindow *window);
gint gdk_window_get_width(GdkWindow *window);
gint gdk_window_get_height(GdkWindow *window);
cairo_region_t *gdk_window_get_visible_region(GdkWindow *window);
GdkDrawingContext *gdk_window_begin_draw_frame(GdkWindow *window,
                                              const cairo_region_t *region);
cairo_t *gdk_drawing_context_get_cairo_context(GdkDrawingContext *context);
void gdk_window_end_draw_frame(GdkWindow *window, GdkDrawingContext *context);

#endif
