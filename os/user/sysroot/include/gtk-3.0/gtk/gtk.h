/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_GTK_H
#define _TRUEUNIX_GTK_H

#include <glib.h>
#include <glib-object.h>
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
GtkWidget *gtk_button_new_with_label(const gchar *label);

void gtk_widget_show_all(GtkWidget *widget);
void gtk_widget_destroy(GtkWidget *widget);

unsigned long g_signal_connect_data(gpointer instance,
                                    const gchar *detailed_signal,
                                    GCallback c_handler,
                                    gpointer data,
                                    gpointer destroy_data,
                                    int connect_flags);

#define g_signal_connect(instance, detailed_signal, c_handler, data) \
    g_signal_connect_data((instance), (detailed_signal), (c_handler), (data), NULL, 0)

#endif
