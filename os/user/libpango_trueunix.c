/* ReUnix project code; not part of original Research Unix V7. */
/*
 * True Unix Pango / PangoCairo text layout library over Cairo.
 */

#include <pango/pangocairo.h>
#include <stdlib.h>
#include <string.h>

struct _PangoFontDescription {
    char family[32];
    int size;
};

struct _PangoLayout {
    cairo_t *cr;
    char text[128];
    int size;
};

PangoFontDescription *pango_font_description_from_string(const char *str)
{
    PangoFontDescription *d = (PangoFontDescription *)calloc(1, sizeof(PangoFontDescription));
    if (d == NULL)
        return NULL;
    if (str)
        strncpy(d->family, str, sizeof(d->family) - 1U);
    d->size = 10;
    return d;
}

void pango_font_description_free(PangoFontDescription *desc)
{
    free(desc);
}

PangoLayout *pango_cairo_create_layout(cairo_t *cr)
{
    PangoLayout *l = (PangoLayout *)calloc(1, sizeof(PangoLayout));
    if (l == NULL)
        return NULL;
    l->cr = cr;
    l->size = 10;
    return l;
}

void pango_layout_set_text(PangoLayout *layout, const char *text, int length)
{
    int n;
    if (layout == NULL || text == NULL)
        return;
    n = (length < 0) ? (int)strlen(text) : length;
    if (n >= (int)sizeof(layout->text))
        n = (int)sizeof(layout->text) - 1;
    memcpy(layout->text, text, (size_t)n);
    layout->text[n] = '\0';
}

void pango_layout_set_font_description(PangoLayout *layout,
                                       const PangoFontDescription *desc)
{
    if (layout != NULL && desc != NULL)
        layout->size = desc->size;
}

void pango_layout_get_pixel_size(PangoLayout *layout, int *width, int *height)
{
    int len = (layout != NULL) ? (int)strlen(layout->text) : 0;
    if (width)
        *width = len * 6;
    if (height)
        *height = 8;
}

void pango_cairo_show_layout(cairo_t *cr, PangoLayout *layout)
{
    if (cr != NULL && layout != NULL && layout->text[0])
        cairo_show_text(cr, layout->text);
}
