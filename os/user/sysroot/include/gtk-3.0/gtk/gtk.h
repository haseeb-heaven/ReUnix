/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_GTK_H
#define _TRUEUNIX_GTK_H

#include <glib.h>
#include <glib-object.h>
#include <gio/gio.h>
#include <gdk/gdk.h>
#include <cairo.h>
#include <pango/pangocairo.h>

typedef enum {
    GTK_WINDOW_TOPLEVEL = 0,
    GTK_WINDOW_POPUP = 1
} GtkWindowType;

typedef enum {
    GTK_ORIENTATION_HORIZONTAL = 0,
    GTK_ORIENTATION_VERTICAL = 1
} GtkOrientation;

typedef struct _GtkWidget GtkWidget;
typedef struct _GtkWindow GtkWindow;
typedef struct _GtkContainer GtkContainer;
typedef struct _GtkBox GtkBox;

typedef void (*GCallback)(void);

#define GTK_WINDOW(w)    ((GtkWindow *)(w))
#define GTK_CONTAINER(w) ((GtkContainer *)(w))
#define GTK_BOX(w)       ((GtkBox *)(w))
#define G_CALLBACK(f)    ((GCallback)(f))

void gtk_init(int *argc, char ***argv);
void gtk_main(void);
void gtk_main_quit(void);

GtkWidget *gtk_window_new(GtkWindowType type);
void gtk_window_set_title(GtkWindow *window, const gchar *title);
void gtk_window_set_default_size(GtkWindow *window, gint width, gint height);

GtkWidget *gtk_box_new(GtkOrientation orientation, gint spacing);
void gtk_box_pack_start(GtkBox *box, GtkWidget *child,
                        gboolean expand, gboolean fill, guint padding);
void gtk_container_add(GtkContainer *container, GtkWidget *widget);
void gtk_container_set_border_width(GtkContainer *container, guint border_width);

GtkWidget *gtk_label_new(const gchar *str);
void gtk_label_set_text(GtkWidget *label, const gchar *str);
void gtk_label_set_markup(GtkWidget *label, const gchar *str);
GtkWidget *gtk_button_new_with_label(const gchar *label);
void gtk_widget_set_app_paintable(GtkWidget *widget, gboolean app_paintable);
#define GTK_LABEL(obj) ((GtkWidget *)(obj))

#define GTK_IS_WIDGET(obj)     ((obj) != NULL)
#define GTK_IS_WINDOW(obj)     ((obj) != NULL)
#define GTK_IS_ICON_THEME(obj) ((obj) != NULL)
#define GTK_IS_STYLE_CONTEXT(obj) ((obj) != NULL)

gboolean gtk_show_uri_on_window(GtkWindow *parent, const gchar *uri,
                                guint32 timestamp, GError **error);

void gtk_widget_show_all(GtkWidget *widget);
void gtk_widget_destroy(GtkWidget *widget);
void gtk_widget_realize(GtkWidget *widget);
GdkWindow *gtk_widget_get_window(GtkWidget *widget);

typedef enum {
    GTK_PACK_DIRECTION_LTR,
    GTK_PACK_DIRECTION_RTL,
    GTK_PACK_DIRECTION_TTB,
    GTK_PACK_DIRECTION_BTT
} GtkPackDirection;

typedef enum {
    GTK_TEXT_DIR_NONE,
    GTK_TEXT_DIR_LTR,
    GTK_TEXT_DIR_RTL
} GtkTextDirection;

typedef struct {
    gint x;
    gint y;
    gint width;
    gint height;
} GtkAllocation;

typedef struct {
    gint width;
    gint height;
} GtkRequisition;

typedef struct {
    gint left;
    gint right;
    gint top;
    gint bottom;
} GtkBorder;

void gtk_widget_get_allocation(GtkWidget *widget, GtkAllocation *allocation);
void gtk_hsv_to_rgb(gdouble h, gdouble s, gdouble v, gdouble *r, gdouble *g, gdouble *b);
GdkMonitor *gdk_display_get_monitor_at_point(GdkDisplay *display, gint x, gint y);
void gtk_window_move(GtkWindow *window, gint x, gint y);
typedef struct _GtkIconInfo GtkIconInfo;
typedef struct _GtkStyleContext GtkStyleContext;
typedef struct _GtkSettings GtkSettings;
typedef struct _GtkCssProvider GtkCssProvider;
typedef struct _GtkStyleProvider GtkStyleProvider;

#define GTK_STYLE_PROVIDER(o) ((GtkStyleProvider *)(o))
#define GTK_STYLE_PROVIDER_PRIORITY_FALLBACK 1
#define GTK_STYLE_PROVIDER_PRIORITY_THEME    200
#define GTK_STYLE_PROVIDER_PRIORITY_SETTINGS 400
#define GTK_STYLE_PROVIDER_PRIORITY_APPLICATION 600
#define GTK_STYLE_PROVIDER_PRIORITY_USER     800

GtkCssProvider *gtk_css_provider_new(void);
void gtk_css_provider_load_from_data(GtkCssProvider *css_provider, const gchar *data,
                                    gssize length, GError **error);
GtkStyleContext *gtk_style_context_new(void);
void gtk_style_context_add_provider(GtkStyleContext *context, GtkStyleProvider *provider,
                                   guint priority);

typedef enum {
    GTK_STATE_FLAG_NORMAL = 0,
    GTK_STATE_FLAG_ACTIVE = 1 << 0,
    GTK_STATE_FLAG_PRELIGHT = 1 << 1,
    GTK_STATE_FLAG_SELECTED = 1 << 2,
    GTK_STATE_FLAG_INSENSITIVE = 1 << 3,
    GTK_STATE_FLAG_INCONSISTENT = 1 << 4,
    GTK_STATE_FLAG_FOCUSED = 1 << 5,
    GTK_STATE_FLAG_BACKDROP = 1 << 6,
    GTK_STATE_FLAG_DIR_LTR = 1 << 7,
    GTK_STATE_FLAG_DIR_RTL = 1 << 8,
    GTK_STATE_FLAG_LINK = 1 << 9,
    GTK_STATE_FLAG_VISITED = 1 << 10,
    GTK_STATE_FLAG_CHECKED = 1 << 11,
    GTK_STATE_FLAG_DROP_ACTIVE = 1 << 12
} GtkStateFlags;

typedef struct _GtkIconTheme GtkIconTheme;
typedef struct _GtkIconInfo GtkIconInfo;
typedef struct _GtkStyleContext GtkStyleContext;
typedef struct _GtkSettings GtkSettings;

GtkIconTheme *gtk_icon_theme_get_default(void);
GtkIconInfo *gtk_icon_theme_lookup_icon(GtkIconTheme *icon_theme, const gchar *icon_name,
                                       gint size, gint flags);
gchar *gtk_icon_info_get_filename(GtkIconInfo *icon_info);
GtkStyleContext *gtk_widget_get_style_context(GtkWidget *widget);
void gtk_style_context_get(GtkStyleContext *context, GtkStateFlags state, ...);
GdkScreen *gtk_widget_get_screen(GtkWidget *widget);
GdkDisplay *gtk_widget_get_display(GtkWidget *widget);
GtkSettings *gtk_widget_get_settings(GtkWidget *widget);
GtkSettings *gtk_settings_get_for_screen(GdkScreen *screen);
void gtk_widget_queue_draw(GtkWidget *widget);

#endif
