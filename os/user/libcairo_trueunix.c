/* ReUnix project code; not part of original Research Unix V7. */
/*
 * True Unix Cairo 2D drawing library over X11 Xlib surfaces.
 */

#include <cairo.h>
#include <cairo-xlib.h>
#include <stdlib.h>
#include <string.h>

struct _cairo_surface {
    Display *dpy;
    Drawable drawable;
    int width;
    int height;
    GC gc;
};

struct _cairo {
    cairo_surface_t *surface;
    cairo_status_t status;
    uint32_t fg;
    int cur_x;
    int cur_y;
    int has_rect;
    int rx, ry, rw, rh;
    int has_line;
    int lx0, ly0, lx1, ly1;
};

static uint32_t clamp_u8(double v)
{
    if (v <= 0.0)
        return 0U;
    if (v >= 1.0)
        return 255U;
    return (uint32_t)(v * 255.0 + 0.5);
}

cairo_surface_t *cairo_xlib_surface_create(Display *dpy, Drawable drawable,
                                           void *visual, int width, int height)
{
    cairo_surface_t *s = (cairo_surface_t *)calloc(1, sizeof(cairo_surface_t));
    (void)visual;
    if (s == NULL)
        return NULL;
    s->dpy = dpy;
    s->drawable = drawable;
    s->width = width;
    s->height = height;
    s->gc = XCreateGC(dpy, drawable, 0, NULL);
    return s;
}

cairo_t *cairo_create(cairo_surface_t *target)
{
    cairo_t *cr = (cairo_t *)calloc(1, sizeof(cairo_t));
    if (cr == NULL)
        return NULL;
    cr->surface = target;
    cr->status = (target != NULL) ? CAIRO_STATUS_SUCCESS : CAIRO_STATUS_NO_MEMORY;
    cr->fg = 0x00ffffffU;
    return cr;
}

void cairo_destroy(cairo_t *cr)
{
    free(cr);
}

cairo_status_t cairo_status(cairo_t *cr)
{
    return (cr != NULL) ? cr->status : CAIRO_STATUS_NO_MEMORY;
}

void cairo_set_source_rgb(cairo_t *cr, double red, double green, double blue)
{
    uint32_t r, g, b;
    if (cr == NULL)
        return;
    r = clamp_u8(red);
    g = clamp_u8(green);
    b = clamp_u8(blue);
    cr->fg = (r << 16) | (g << 8) | b;
    if (cr->surface != NULL)
        XSetForeground(cr->surface->dpy, cr->surface->gc, cr->fg);
}

void cairo_set_line_width(cairo_t *cr, double width)
{
    (void)cr;
    (void)width;
}

void cairo_rectangle(cairo_t *cr, double x, double y, double width, double height)
{
    if (cr == NULL)
        return;
    cr->has_rect = 1;
    cr->rx = (int)x;
    cr->ry = (int)y;
    cr->rw = (int)width;
    cr->rh = (int)height;
}

void cairo_fill(cairo_t *cr)
{
    if (cr == NULL || cr->surface == NULL || !cr->has_rect)
        return;
    XFillRectangle(cr->surface->dpy, cr->surface->drawable, cr->surface->gc,
                   cr->rx, cr->ry, (unsigned int)cr->rw, (unsigned int)cr->rh);
    cr->has_rect = 0;
}

void cairo_stroke(cairo_t *cr)
{
    if (cr == NULL || cr->surface == NULL)
        return;
    if (cr->has_rect) {
        XDrawRectangle(cr->surface->dpy, cr->surface->drawable, cr->surface->gc,
                       cr->rx, cr->ry, (unsigned int)cr->rw, (unsigned int)cr->rh);
        cr->has_rect = 0;
    }
    if (cr->has_line) {
        XDrawLine(cr->surface->dpy, cr->surface->drawable, cr->surface->gc,
                  cr->lx0, cr->ly0, cr->lx1, cr->ly1);
        cr->has_line = 0;
    }
}

void cairo_move_to(cairo_t *cr, double x, double y)
{
    if (cr == NULL)
        return;
    cr->cur_x = (int)x;
    cr->cur_y = (int)y;
}

void cairo_line_to(cairo_t *cr, double x, double y)
{
    if (cr == NULL)
        return;
    cr->has_line = 1;
    cr->lx0 = cr->cur_x;
    cr->ly0 = cr->cur_y;
    cr->lx1 = (int)x;
    cr->ly1 = (int)y;
    cr->cur_x = cr->lx1;
    cr->cur_y = cr->ly1;
}

void cairo_show_text(cairo_t *cr, const char *utf8)
{
    if (cr == NULL || cr->surface == NULL || utf8 == NULL)
        return;
    XDrawString(cr->surface->dpy, cr->surface->drawable, cr->surface->gc,
                cr->cur_x, cr->cur_y, utf8, (int)strlen(utf8));
}

void cairo_surface_flush(cairo_surface_t *surface)
{
    if (surface != NULL)
        XFlush(surface->dpy);
}

void cairo_surface_destroy(cairo_surface_t *surface)
{
    if (surface == NULL)
        return;
    if (surface->gc != NULL)
        XFreeGC(surface->dpy, surface->gc);
    free(surface);
}

void cairo_set_source_rgba(cairo_t *cr, double red, double green, double blue, double alpha)
{
    (void)alpha;
    cairo_set_source_rgb(cr, red, green, blue);
}

struct _cairo_pattern {
    cairo_surface_t *surface;
};

cairo_surface_t *cairo_surface_create_similar(cairo_surface_t *other, cairo_content_t content,
                                              int width, int height)
{
    cairo_surface_t *surface = (cairo_surface_t *)calloc(1, sizeof(cairo_surface_t));
    (void)other;
    (void)content;
    if (surface != NULL) {
        surface->width = width;
        surface->height = height;
    }
    return surface;
}

cairo_content_t cairo_surface_get_content(cairo_surface_t *surface)
{
    (void)surface;
    return CAIRO_CONTENT_COLOR_ALPHA;
}

cairo_pattern_t *cairo_pattern_create_for_surface(cairo_surface_t *surface)
{
    cairo_pattern_t *pattern = (cairo_pattern_t *)calloc(1, sizeof(cairo_pattern_t));
    if (pattern != NULL)
        pattern->surface = surface;
    return pattern;
}

void cairo_pattern_destroy(cairo_pattern_t *pattern)
{
    free(pattern);
}

void cairo_set_source(cairo_t *cr, cairo_pattern_t *source)
{
    (void)cr;
    (void)source;
}

void cairo_set_source_surface(cairo_t *cr, cairo_surface_t *surface, double x, double y)
{
    (void)cr;
    (void)surface;
    (void)x;
    (void)y;
}

cairo_pattern_t *cairo_get_source(cairo_t *cr)
{
    return cairo_pattern_create_for_surface(cr != NULL ? cr->surface : NULL);
}

void cairo_pattern_set_extend(cairo_pattern_t *pattern, int extend)
{
    (void)pattern;
    (void)extend;
}

void cairo_paint(cairo_t *cr)
{
    (void)cr;
}

struct _cairo_region {
    cairo_rectangle_int_t rect;
    int has_rect;
};

void cairo_scale(cairo_t *cr, double sx, double sy)
{
    (void)cr;
    (void)sx;
    (void)sy;
}

void cairo_set_operator(cairo_t *cr, int op)
{
    (void)cr;
    (void)op;
}

cairo_surface_type_t cairo_surface_get_type(cairo_surface_t *surface)
{
    (void)surface;
    return CAIRO_SURFACE_TYPE_XLIB;
}

Drawable cairo_xlib_surface_get_drawable(cairo_surface_t *surface)
{
    return surface != NULL ? surface->drawable : 0;
}

cairo_region_t *cairo_region_create(void)
{
    return (cairo_region_t *)calloc(1, sizeof(cairo_region_t));
}

cairo_region_t *cairo_region_create_rectangle(const cairo_rectangle_int_t *rectangle)
{
    cairo_region_t *region = (cairo_region_t *)calloc(1, sizeof(cairo_region_t));
    if (region != NULL && rectangle != NULL) {
        region->rect = *rectangle;
        region->has_rect = 1;
    }
    return region;
}

void cairo_region_destroy(cairo_region_t *region)
{
    free(region);
}

void cairo_paint_with_alpha(cairo_t *cr, double alpha)
{
    (void)cr;
    (void)alpha;
}

cairo_surface_t *cairo_image_surface_create_for_data(unsigned char *data,
                                                    cairo_format_t format,
                                                    int width, int height, int stride)
{
    cairo_surface_t *surface = (cairo_surface_t *)calloc(1, sizeof(cairo_surface_t));
    (void)data;
    (void)format;
    (void)stride;
    if (surface != NULL) {
        surface->width = width;
        surface->height = height;
    }
    return surface;
}

int cairo_format_stride_for_width(cairo_format_t format, int width)
{
    (void)format;
    return width * 4;
}

void cairo_new_path(cairo_t *cr)
{
    (void)cr;
}

void cairo_arc(cairo_t *cr, double xc, double yc, double radius,
               double angle1, double angle2)
{
    (void)cr;
    (void)xc;
    (void)yc;
    (void)radius;
    (void)angle1;
    (void)angle2;
}
