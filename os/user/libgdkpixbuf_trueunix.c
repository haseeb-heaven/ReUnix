/* ReUnix project code; not part of original Research Unix V7. */
/*
 * True Unix GdkPixbuf bring-up library: in-memory RGB/RGBA buffers with
 * scaling, compositing, and a PPM (P6) file loader.
 */

#include <gdk-pixbuf/gdk-pixbuf.h>
#include <glib-object.h>
#include <glib/gstdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

GQuark gdk_pixbuf_error_quark(void)
{
    return g_quark_from_static_string("gdk-pixbuf-error-quark");
}

static GdkPixbuf *pixbuf_alloc(gint width, gint height, gboolean has_alpha)
{
    GdkPixbuf *pixbuf;

    if (width <= 0 || height <= 0)
        return NULL;
    pixbuf = (GdkPixbuf *)calloc(1, sizeof(GdkPixbuf));
    if (pixbuf == NULL)
        return NULL;
    pixbuf->g_type = G_TYPE_OBJECT;
    pixbuf->ref_count = 1U;
    pixbuf->width = width;
    pixbuf->height = height;
    pixbuf->has_alpha = has_alpha;
    pixbuf->n_channels = has_alpha ? 4 : 3;
    pixbuf->rowstride = width * pixbuf->n_channels;
    pixbuf->pixels = (guchar *)calloc((gsize)height * (gsize)pixbuf->rowstride + 1U, 1);
    if (pixbuf->pixels == NULL) {
        free(pixbuf);
        return NULL;
    }
    return pixbuf;
}

static void pixbuf_free(GdkPixbuf *pixbuf)
{
    if (pixbuf->destroy_fn != NULL)
        pixbuf->destroy_fn(pixbuf->destroy_fn_data);
    else
        free(pixbuf->pixels);
    {
        guint i;
        for (i = 0; i < pixbuf->n_options; i++) {
            free(pixbuf->option_keys[i]);
            free(pixbuf->option_values[i]);
        }
    }
    free(pixbuf);
}

GdkPixbuf *gdk_pixbuf_ref(GdkPixbuf *pixbuf)
{
    if (pixbuf != NULL)
        pixbuf->ref_count++;
    return pixbuf;
}

void gdk_pixbuf_unref(GdkPixbuf *pixbuf)
{
    if (pixbuf == NULL)
        return;
    if (pixbuf->ref_count > 1U) {
        pixbuf->ref_count--;
        return;
    }
    pixbuf_free(pixbuf);
}

GdkPixbuf *gdk_pixbuf_new(gint colorspace, gboolean has_alpha, gint bits_per_sample,
                          gint width, gint height)
{
    (void)colorspace;
    (void)bits_per_sample;
    return pixbuf_alloc(width, height, has_alpha);
}

GdkPixbuf *gdk_pixbuf_new_from_data(const guchar *data, gint colorspace, gboolean has_alpha,
                                   gint bits_per_sample, gint width, gint height,
                                   gint rowstride, GDestroyNotify destroy_fn,
                                   gpointer destroy_fn_data)
{
    GdkPixbuf *pixbuf;
    (void)colorspace;
    (void)bits_per_sample;
    if (data == NULL)
        return NULL;
    pixbuf = (GdkPixbuf *)calloc(1, sizeof(GdkPixbuf));
    if (pixbuf == NULL)
        return NULL;
    pixbuf->g_type = G_TYPE_OBJECT;
    pixbuf->ref_count = 1U;
    pixbuf->width = width;
    pixbuf->height = height;
    pixbuf->has_alpha = has_alpha;
    pixbuf->n_channels = has_alpha ? 4 : 3;
    pixbuf->rowstride = rowstride;
    pixbuf->pixels = (guchar *)data;
    pixbuf->destroy_fn = destroy_fn;
    pixbuf->destroy_fn_data = destroy_fn_data;
    return pixbuf;
}

static gint read_ppm_int(int fd, gboolean *ok)
{
    gchar c;
    gint value = 0;
    gboolean any = FALSE;

    if (!*ok)
        return 0;
    while (read(fd, &c, 1) == 1) {
        if (c >= '0' && c <= '9') {
            value = value * 10 + (c - '0');
            any = TRUE;
        } else if (any) {
            return value;
        } else if (c == '#') {
            while (read(fd, &c, 1) == 1 && c != '\n')
                ;
        }
    }
    *ok = FALSE;
    return value;
}

static GdkPixbuf *pixbuf_load_ppm(const gchar *filename, GError **error)
{
    int fd;
    gchar magic[2];
    gboolean ok = TRUE;
    gint width;
    gint height;
    gint maxval;
    GdkPixbuf *pixbuf;
    gsize total;
    gsize read_total = 0;

    fd = g_open(filename, 0, 0);
    if (fd < 0) {
        if (error != NULL)
            g_set_error(error, GDK_PIXBUF_ERROR, 0, "Failed to open file \"%s\"", filename);
        return NULL;
    }
    if (read(fd, magic, 2) != 2 || magic[0] != 'P' || magic[1] != '6')
        ok = FALSE;
    width = read_ppm_int(fd, &ok);
    height = read_ppm_int(fd, &ok);
    maxval = read_ppm_int(fd, &ok);
    (void)maxval;
    if (!ok || width <= 0 || height <= 0) {
        close(fd);
        if (error != NULL)
            g_set_error(error, GDK_PIXBUF_ERROR, 0, "Unsupported image format in \"%s\"", filename);
        return NULL;
    }
    pixbuf = pixbuf_alloc(width, height, FALSE);
    if (pixbuf == NULL) {
        close(fd);
        return NULL;
    }
    total = (gsize)height * (gsize)pixbuf->rowstride;
    while (read_total < total) {
        int n = (int)read(fd, pixbuf->pixels + read_total, total - read_total);
        if (n <= 0)
            break;
        read_total += (gsize)n;
    }
    close(fd);
    return pixbuf;
}

GdkPixbuf *gdk_pixbuf_new_from_file(const gchar *filename, GError **error)
{
    return pixbuf_load_ppm(filename, error);
}

GdkPixbuf *gdk_pixbuf_new_from_file_at_size(const gchar *filename, gint width, gint height,
                                           GError **error)
{
    GdkPixbuf *src = gdk_pixbuf_new_from_file(filename, error);
    GdkPixbuf *scaled;
    if (src == NULL)
        return NULL;
    scaled = gdk_pixbuf_scale_simple(src, width, height, GDK_INTERP_BILINEAR);
    gdk_pixbuf_unref(src);
    return scaled;
}

GdkPixbuf *gdk_pixbuf_new_from_stream_at_scale(gpointer stream, gint width, gint height,
                                              gboolean preserve_aspect_ratio,
                                              gpointer cancellable, GError **error)
{
    (void)stream;
    (void)width;
    (void)height;
    (void)preserve_aspect_ratio;
    (void)cancellable;
    if (error != NULL)
        g_set_error(error, GDK_PIXBUF_ERROR, 0, "Stream loading not supported");
    return NULL;
}

gint gdk_pixbuf_get_width(const GdkPixbuf *pixbuf)
{
    return pixbuf != NULL ? pixbuf->width : 0;
}

gint gdk_pixbuf_get_height(const GdkPixbuf *pixbuf)
{
    return pixbuf != NULL ? pixbuf->height : 0;
}

gint gdk_pixbuf_get_rowstride(const GdkPixbuf *pixbuf)
{
    return pixbuf != NULL ? pixbuf->rowstride : 0;
}

gint gdk_pixbuf_get_n_channels(const GdkPixbuf *pixbuf)
{
    return pixbuf != NULL ? pixbuf->n_channels : 0;
}

gboolean gdk_pixbuf_get_has_alpha(const GdkPixbuf *pixbuf)
{
    return pixbuf != NULL ? pixbuf->has_alpha : FALSE;
}

guchar *gdk_pixbuf_get_pixels(const GdkPixbuf *pixbuf)
{
    return pixbuf != NULL ? pixbuf->pixels : NULL;
}

void gdk_pixbuf_fill(GdkPixbuf *pixbuf, guint32 pixel)
{
    guchar r = (guchar)((pixel >> 24) & 0xFFU);
    guchar g = (guchar)((pixel >> 16) & 0xFFU);
    guchar b = (guchar)((pixel >> 8) & 0xFFU);
    guchar a = (guchar)(pixel & 0xFFU);
    gint x, y;
    if (pixbuf == NULL || pixbuf->pixels == NULL)
        return;
    for (y = 0; y < pixbuf->height; y++) {
        guchar *row = pixbuf->pixels + (gsize)y * pixbuf->rowstride;
        for (x = 0; x < pixbuf->width; x++) {
            row[x * pixbuf->n_channels] = r;
            row[x * pixbuf->n_channels + 1] = g;
            row[x * pixbuf->n_channels + 2] = b;
            if (pixbuf->n_channels == 4)
                row[x * pixbuf->n_channels + 3] = a;
        }
    }
}

GdkPixbuf *gdk_pixbuf_copy(const GdkPixbuf *pixbuf)
{
    GdkPixbuf *copy;
    gsize total;
    if (pixbuf == NULL)
        return NULL;
    copy = pixbuf_alloc(pixbuf->width, pixbuf->height, pixbuf->has_alpha);
    if (copy == NULL)
        return NULL;
    total = (gsize)pixbuf->height * pixbuf->rowstride;
    memcpy(copy->pixels, pixbuf->pixels, total);
    return copy;
}

GdkPixbuf *gdk_pixbuf_scale_simple(const GdkPixbuf *src, gint dest_width, gint dest_height,
                                  gint interp_type)
{
    GdkPixbuf *dest;
    if (src == NULL)
        return NULL;
    dest = pixbuf_alloc(dest_width, dest_height, src->has_alpha);
    if (dest == NULL)
        return NULL;
    gdk_pixbuf_scale(src, dest, 0, 0, dest_width, dest_height, 0, 0,
                     (gdouble)dest_width / (gdouble)src->width,
                     (gdouble)dest_height / (gdouble)src->height, interp_type);
    return dest;
}

void gdk_pixbuf_scale(const GdkPixbuf *src, GdkPixbuf *dest, gint dest_x, gint dest_y,
                     gint dest_width, gint dest_height, gdouble offset_x, gdouble offset_y,
                     gdouble scale_x, gdouble scale_y, gint interp_type)
{
    gint x, y;
    (void)interp_type;
    if (src == NULL || dest == NULL)
        return;
    for (y = 0; y < dest_height; y++) {
        gint sy = (gint)((y + offset_y) / scale_y);
        if (sy < 0 || sy >= src->height)
            continue;
        for (x = 0; x < dest_width; x++) {
            gint sx = (gint)((x + offset_x) / scale_x);
            gint c;
            if (sx < 0 || sx >= src->width)
                continue;
            for (c = 0; c < dest->n_channels && c < src->n_channels; c++) {
                dest->pixels[(gsize)(dest_y + y) * dest->rowstride +
                             (gsize)(dest_x + x) * dest->n_channels + c] =
                    src->pixels[(gsize)sy * src->rowstride + (gsize)sx * src->n_channels + c];
            }
        }
    }
}

void gdk_pixbuf_composite(const GdkPixbuf *src, GdkPixbuf *dest, gint dest_x, gint dest_y,
                         gint dest_width, gint dest_height, gdouble offset_x, gdouble offset_y,
                         gdouble scale_x, gdouble scale_y, gint interp_type, gint overall_alpha)
{
    (void)overall_alpha;
    gdk_pixbuf_scale(src, dest, dest_x, dest_y, dest_width, dest_height,
                     offset_x, offset_y, scale_x, scale_y, interp_type);
}

void gdk_pixbuf_copy_area(const GdkPixbuf *src_pixbuf, gint src_x, gint src_y,
                          gint width, gint height, GdkPixbuf *dest_pixbuf,
                          gint dest_x, gint dest_y)
{
    gint x, y, c;
    if (src_pixbuf == NULL || dest_pixbuf == NULL)
        return;
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            for (c = 0; c < dest_pixbuf->n_channels && c < src_pixbuf->n_channels; c++) {
                dest_pixbuf->pixels[(gsize)(dest_y + y) * dest_pixbuf->rowstride +
                                    (gsize)(dest_x + x) * dest_pixbuf->n_channels + c] =
                    src_pixbuf->pixels[(gsize)(src_y + y) * src_pixbuf->rowstride +
                                      (gsize)(src_x + x) * src_pixbuf->n_channels + c];
            }
        }
    }
}

gboolean gdk_pixbuf_save(GdkPixbuf *pixbuf, const gchar *filename, const gchar *type,
                        GError **error, ...)
{
    (void)pixbuf;
    (void)filename;
    (void)type;
    if (error != NULL)
        g_set_error(error, GDK_PIXBUF_ERROR, 0, "Saving pixbufs is not supported");
    return FALSE;
}

gchar *gdk_pixbuf_get_option(GdkPixbuf *pixbuf, const gchar *key)
{
    guint i;
    if (pixbuf == NULL || key == NULL)
        return NULL;
    for (i = 0; i < pixbuf->n_options; i++) {
        if (strcmp(pixbuf->option_keys[i], key) == 0)
            return pixbuf->option_values[i];
    }
    return NULL;
}

GdkPixbufFormat *gdk_pixbuf_get_file_info(const gchar *filename, gint *width, gint *height)
{
    static GdkPixbufFormat format = { "ppm" };
    GdkPixbuf *pixbuf = pixbuf_load_ppm(filename, NULL);
    if (pixbuf == NULL)
        return NULL;
    if (width != NULL)
        *width = pixbuf->width;
    if (height != NULL)
        *height = pixbuf->height;
    gdk_pixbuf_unref(pixbuf);
    return &format;
}

const gchar *gdk_pixbuf_format_get_name(GdkPixbufFormat *format)
{
    return (format != NULL && format->name != NULL) ? format->name : "ppm";
}

GdkPixbuf *gdk_pixbuf_apply_embedded_orientation(GdkPixbuf *src)
{
    return gdk_pixbuf_ref(src);
}
