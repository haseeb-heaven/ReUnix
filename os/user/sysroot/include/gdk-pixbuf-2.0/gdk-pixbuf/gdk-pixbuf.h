/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_GDK_PIXBUF_H
#define _TRUEUNIX_GDK_PIXBUF_H

#include <glib.h>
#include <glib-object.h>
#include <gio/gio.h>

G_BEGIN_DECLS

typedef struct _GdkPixbuf GdkPixbuf;
typedef struct _GdkPixbufFormat GdkPixbufFormat;

struct _GdkPixbufFormat {
    gchar *name;
};

#define GDK_COLORSPACE_RGB 0

#define GDK_INTERP_NEAREST  0
#define GDK_INTERP_TILES    1
#define GDK_INTERP_BILINEAR 2
#define GDK_INTERP_HYPER    3

#define GDK_PIXBUF_ERROR gdk_pixbuf_error_quark()
GQuark gdk_pixbuf_error_quark(void);

struct _GdkPixbuf {
    gsize g_type;
    guint ref_count;
    gint width;
    gint height;
    gint rowstride;
    gint n_channels;
    gboolean has_alpha;
    guchar *pixels;
    gchar *option_keys[8];
    gchar *option_values[8];
    guint n_options;
    GDestroyNotify destroy_fn;
    gpointer destroy_fn_data;
};

GdkPixbuf *gdk_pixbuf_new(gint colorspace, gboolean has_alpha, gint bits_per_sample,
                          gint width, gint height);
GdkPixbuf *gdk_pixbuf_new_from_data(const guchar *data, gint colorspace, gboolean has_alpha,
                                   gint bits_per_sample, gint width, gint height,
                                   gint rowstride, GDestroyNotify destroy_fn,
                                   gpointer destroy_fn_data);
GdkPixbuf *gdk_pixbuf_new_from_file(const gchar *filename, GError **error);
GdkPixbuf *gdk_pixbuf_new_from_file_at_size(const gchar *filename, gint width, gint height,
                                           GError **error);
GdkPixbuf *gdk_pixbuf_new_from_stream_at_scale(gpointer stream, gint width, gint height,
                                              gboolean preserve_aspect_ratio,
                                              gpointer cancellable, GError **error);
gint gdk_pixbuf_get_width(const GdkPixbuf *pixbuf);
gint gdk_pixbuf_get_height(const GdkPixbuf *pixbuf);
gint gdk_pixbuf_get_rowstride(const GdkPixbuf *pixbuf);
gint gdk_pixbuf_get_n_channels(const GdkPixbuf *pixbuf);
gboolean gdk_pixbuf_get_has_alpha(const GdkPixbuf *pixbuf);
guchar *gdk_pixbuf_get_pixels(const GdkPixbuf *pixbuf);
void gdk_pixbuf_fill(GdkPixbuf *pixbuf, guint32 pixel);
GdkPixbuf *gdk_pixbuf_copy(const GdkPixbuf *pixbuf);
GdkPixbuf *gdk_pixbuf_scale_simple(const GdkPixbuf *src, gint dest_width, gint dest_height,
                                  gint interp_type);
void gdk_pixbuf_scale(const GdkPixbuf *src, GdkPixbuf *dest, gint dest_x, gint dest_y,
                     gint dest_width, gint dest_height, gdouble offset_x, gdouble offset_y,
                     gdouble scale_x, gdouble scale_y, gint interp_type);
void gdk_pixbuf_composite(const GdkPixbuf *src, GdkPixbuf *dest, gint dest_x, gint dest_y,
                         gint dest_width, gint dest_height, gdouble offset_x, gdouble offset_y,
                         gdouble scale_x, gdouble scale_y, gint interp_type, gint overall_alpha);
void gdk_pixbuf_copy_area(const GdkPixbuf *src_pixbuf, gint src_x, gint src_y,
                          gint width, gint height, GdkPixbuf *dest_pixbuf,
                          gint dest_x, gint dest_y);
gboolean gdk_pixbuf_save(GdkPixbuf *pixbuf, const gchar *filename, const gchar *type,
                        GError **error, ...);
gchar *gdk_pixbuf_get_option(GdkPixbuf *pixbuf, const gchar *key);
GdkPixbufFormat *gdk_pixbuf_get_file_info(const gchar *filename, gint *width, gint *height);
const gchar *gdk_pixbuf_format_get_name(GdkPixbufFormat *format);
GdkPixbuf *gdk_pixbuf_apply_embedded_orientation(GdkPixbuf *src);
GdkPixbuf *gdk_pixbuf_ref(GdkPixbuf *pixbuf);
void gdk_pixbuf_unref(GdkPixbuf *pixbuf);

G_END_DECLS

#endif
