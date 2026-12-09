/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_PANGOCAIRO_H
#define _TRUEUNIX_PANGOCAIRO_H

#include <cairo.h>
#include <pango/pango.h>

PangoLayout *pango_cairo_create_layout(cairo_t *cr);
void pango_cairo_show_layout(cairo_t *cr, PangoLayout *layout);

#endif
