/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_CAIRO_H
#define _TRUEUNIX_CAIRO_H

typedef enum _cairo_status {
    CAIRO_STATUS_SUCCESS = 0,
    CAIRO_STATUS_NO_MEMORY = 1,
    CAIRO_STATUS_INVALID_FORMAT = 2
} cairo_status_t;

typedef struct _cairo_surface cairo_surface_t;
typedef struct _cairo cairo_t;
typedef struct _cairo_pattern cairo_pattern_t;
typedef int cairo_content_t;

typedef enum _cairo_format {
    CAIRO_FORMAT_ARGB32,
    CAIRO_FORMAT_RGB24,
    CAIRO_FORMAT_A8,
    CAIRO_FORMAT_A1
} cairo_format_t;

cairo_surface_t *cairo_image_surface_create_for_data(unsigned char *data,
                                                    cairo_format_t format,
                                                    int width, int height, int stride);
int cairo_format_stride_for_width(cairo_format_t format, int width);
void cairo_new_path(cairo_t *cr);
void cairo_arc(cairo_t *cr, double xc, double yc, double radius,
               double angle1, double angle2);

#define CAIRO_CONTENT_COLOR       0x1000
#define CAIRO_CONTENT_ALPHA       0x2000
#define CAIRO_CONTENT_COLOR_ALPHA 0x3000

cairo_t *cairo_create(cairo_surface_t *target);
void cairo_destroy(cairo_t *cr);
cairo_status_t cairo_status(cairo_t *cr);

void cairo_set_source_rgb(cairo_t *cr, double red, double green, double blue);
void cairo_set_source_rgba(cairo_t *cr, double red, double green, double blue, double alpha);
void cairo_set_line_width(cairo_t *cr, double width);
void cairo_rectangle(cairo_t *cr, double x, double y, double width, double height);
void cairo_fill(cairo_t *cr);
void cairo_stroke(cairo_t *cr);
void cairo_move_to(cairo_t *cr, double x, double y);
void cairo_line_to(cairo_t *cr, double x, double y);
void cairo_show_text(cairo_t *cr, const char *utf8);

void cairo_surface_flush(cairo_surface_t *surface);
void cairo_surface_destroy(cairo_surface_t *surface);
cairo_surface_t *cairo_surface_create_similar(cairo_surface_t *other, cairo_content_t content,
                                              int width, int height);
cairo_content_t cairo_surface_get_content(cairo_surface_t *surface);
cairo_pattern_t *cairo_pattern_create_for_surface(cairo_surface_t *surface);
void cairo_pattern_destroy(cairo_pattern_t *pattern);
void cairo_set_source(cairo_t *cr, cairo_pattern_t *source);
void cairo_set_source_surface(cairo_t *cr, cairo_surface_t *surface, double x, double y);
cairo_pattern_t *cairo_get_source(cairo_t *cr);
void cairo_pattern_set_extend(cairo_pattern_t *pattern, int extend);
void cairo_paint(cairo_t *cr);
void cairo_paint_with_alpha(cairo_t *cr, double alpha);
void cairo_scale(cairo_t *cr, double sx, double sy);
void cairo_set_operator(cairo_t *cr, int op);

typedef struct _cairo_region cairo_region_t;
typedef struct _cairo_rectangle_int {
    int x;
    int y;
    int width;
    int height;
} cairo_rectangle_int_t;
typedef enum _cairo_surface_type {
    CAIRO_SURFACE_TYPE_IMAGE,
    CAIRO_SURFACE_TYPE_XLIB
} cairo_surface_type_t;
cairo_region_t *cairo_region_create(void);
cairo_region_t *cairo_region_create_rectangle(const cairo_rectangle_int_t *rectangle);
void cairo_region_destroy(cairo_region_t *region);
cairo_surface_type_t cairo_surface_get_type(cairo_surface_t *surface);

#define CAIRO_OPERATOR_OVER 2

#define CAIRO_EXTEND_NONE    0
#define CAIRO_EXTEND_REPEAT  1
#define CAIRO_EXTEND_REFLECT 2
#define CAIRO_EXTEND_PAD     3

#endif
