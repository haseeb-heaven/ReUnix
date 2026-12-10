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
typedef struct _GtkWidgetClass GtkWidgetClass;
typedef struct _GtkContainerClass GtkContainerClass;
typedef struct _GtkMenuItemClass GtkMenuItemClass;

typedef void (*GCallback)(void);
typedef void (*GtkCallback)(GtkWidget *widget, gpointer data);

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

typedef enum {
    GTK_KIND_WINDOW = 1,
    GTK_KIND_BOX = 2,
    GTK_KIND_LABEL = 3,
    GTK_KIND_BUTTON = 4
} GtkWidgetKind;

#define GTK_MAX_CHILDREN 16

struct _GtkWidget {
    GObject parent_instance;
    GtkWidgetKind kind;
    int width;
    int height;
    int x;
    int y;
    int orientation;
    int spacing;
    int border_width;
    char text[64];
    gulong xwin;
    GtkWidget *children[GTK_MAX_CHILDREN];
    int nchildren;
};

typedef GtkWidget GtkMenuItem;
typedef GtkWidget GtkMenuBar;
typedef GtkWidget GtkWindow;
typedef GtkWidget GtkBox;
typedef GtkWidget GtkContainer;

struct _GtkWidgetClass {
    GObjectClass parent_class;
    void (*destroy)(GtkWidget *widget);
    void (*get_preferred_width)(GtkWidget *widget, gint *minimum, gint *natural);
    void (*get_preferred_height)(GtkWidget *widget, gint *minimum, gint *natural);
    void (*get_preferred_height_for_width)(GtkWidget *widget, gint width,
                                          gint *minimum, gint *natural);
    void (*size_allocate)(GtkWidget *widget, GtkAllocation *allocation);
};

struct _GtkContainerClass {
    GtkWidgetClass parent_class;
    void (*add)(GtkContainer *container, GtkWidget *widget);
    void (*remove)(GtkContainer *container, GtkWidget *widget);
    void (*forall)(GtkContainer *container, gboolean include_internals,
                   GtkCallback callback, gpointer callback_data);
};

struct _GtkMenuItemClass {
    GtkContainerClass parent_class;
    void (*toggle_size_request)(GtkMenuItem *menu_item, gint *request);
};

GType gtk_widget_get_type_base(void);
GType gtk_container_get_type_base(void);
GType gtk_menu_item_get_type_base(void);
GType gtk_menu_bar_get_type_base(void);

#define GTK_TYPE_WIDGET    (gtk_widget_get_type_base())
#define GTK_TYPE_CONTAINER (gtk_container_get_type_base())
#define GTK_TYPE_MENU_ITEM (gtk_menu_item_get_type_base())
#define GTK_TYPE_MENU_BAR  (gtk_menu_bar_get_type_base())

#define GTK_WIDGET(w)          ((GtkWidget *)(w))
#define GTK_WINDOW(w)          ((GtkWindow *)(w))
#define GTK_CONTAINER(w)       ((GtkContainer *)(w))
#define GTK_BOX(w)             ((GtkBox *)(w))
#define GTK_MENU_ITEM(w)       ((GtkMenuItem *)(w))
#define GTK_MENU_BAR(w)        ((GtkMenuBar *)(w))
#define GTK_WIDGET_CLASS(k)    ((GtkWidgetClass *)(k))
#define GTK_CONTAINER_CLASS(k) ((GtkContainerClass *)(k))
#define GTK_MENU_ITEM_CLASS(k) ((GtkMenuItemClass *)(k))
#define GTK_IS_MENU_ITEM(o)    ((o) != NULL)
#define GTK_IS_MENU_BAR(o)     ((o) != NULL)
#define G_CALLBACK(f)          ((GCallback)(f))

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
#define GTK_IMAGE(obj) ((GtkWidget *)(obj))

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

void gtk_widget_get_allocation(GtkWidget *widget, GtkAllocation *allocation);
gboolean gtk_widget_get_visible(GtkWidget *widget);
GtkWidget *gtk_widget_get_parent(GtkWidget *widget);
void gtk_widget_set_parent(GtkWidget *widget, GtkWidget *parent);
void gtk_widget_unparent(GtkWidget *widget);
void gtk_widget_get_preferred_size(GtkWidget *widget, GtkRequisition *minimum_size,
                                   GtkRequisition *natural_size);
void gtk_widget_get_preferred_width(GtkWidget *widget, gint *minimum, gint *natural);
void gtk_widget_size_allocate(GtkWidget *widget, GtkAllocation *allocation);
void gtk_widget_queue_resize(GtkWidget *widget);
GtkTextDirection gtk_widget_get_direction(GtkWidget *widget);
void gtk_widget_style_get(GtkWidget *widget, const gchar *first_property_name, ...);
void gtk_container_remove(GtkContainer *container, GtkWidget *widget);
GtkPackDirection gtk_menu_bar_get_child_pack_direction(GtkMenuBar *menu_bar);
void gtk_menu_item_toggle_size_request(GtkMenuItem *menu_item, gint *request);
void gtk_image_set_pixel_size(GtkWidget *image, gint pixel_size);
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

GtkStateFlags gtk_style_context_get_state(GtkStyleContext *context);
void gtk_style_context_get_padding(GtkStyleContext *context, GtkStateFlags state,
                                  GtkBorder *padding);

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
