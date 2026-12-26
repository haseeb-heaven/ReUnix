/* ReUnix project code; not part of original Research Unix V7 or AT&T System V sources. */
#ifndef RD_H
#define RD_H

#include <time.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <ft2build.h>
#include FT_FREETYPE_H

#define RD_NAME "ReUnix Desktop"
#define RD_VERSION "1.0.0"

#define RD_FONT_UI 0
#define RD_FONT_BOLD 1
#define RD_FONT_SMALL 2
#define RD_FONT_TITLE 3
#define RD_FONT_HEAD 4
#define RD_FONT_MONO 5
#define RD_FONT_MONOB 6
#define RD_FONT_COUNT 7
#define RD_PAL_MAX 256

typedef unsigned long rd_color;
#define RD_RGB(r, g, b) ((((unsigned long)(r)) << 16) | (((unsigned long)(g)) << 8) | (unsigned long)(b))
#define RD_R(c) ((int)(((c) >> 16) & 255))
#define RD_G(c) ((int)(((c) >> 8) & 255))
#define RD_B(c) ((int)((c) & 255))

typedef struct {
    int w;
    int h;
    unsigned char *rgb;
} Canvas;

typedef struct {
    int loaded;
    int w;
    int h;
    int left;
    int top;
    int advance;
    int pitch;
    unsigned char *bm;
} Glyph;

typedef struct {
    FT_Face face;
    int px;
    int ascent;
    int descent;
    int height;
    Glyph glyphs[256];
} RDFont;

typedef struct {
    Display *dpy;
    int screen;
    Window root;
    Visual *visual;
    int depth;
    GC gc;
    int width;
    int height;
    Colormap cmap;
    int npal;
    unsigned char pal_rgb[RD_PAL_MAX][3];
    unsigned long pal_pix[RD_PAL_MAX];
    unsigned char lut[32768];
    FT_Library ft;
    RDFont fonts[RD_FONT_COUNT];
    unsigned char *scratch;
    int scratch_cap;
} RApp;

/* rd_gfx.c */
int rd_init(RApp *a, const char *display_name);
void rd_done(RApp *a);

void cv_init(Canvas *c, int w, int h);
void cv_free(Canvas *c);
void cv_resize(Canvas *c, int w, int h);
void cv_clear(Canvas *c, rd_color col);
void cv_fill_rect(Canvas *c, int x, int y, int w, int h, rd_color col);
void cv_fill_rect_alpha(Canvas *c, int x, int y, int w, int h, rd_color col, int alpha);
void cv_fill_rect_grad(Canvas *c, int x, int y, int w, int h, rd_color top, rd_color bot);
void cv_round_rect_alpha(Canvas *c, int x, int y, int w, int h, int r, rd_color col, int alpha);
void cv_round_rect(Canvas *c, int x, int y, int w, int h, int r, rd_color col);
void cv_round_rect_grad(Canvas *c, int x, int y, int w, int h, int r, rd_color top, rd_color bot);
void cv_round_rect_border(Canvas *c, int x, int y, int w, int h, int r, rd_color col, int alpha, int thick);
void cv_shadow_round(Canvas *c, int x, int y, int w, int h, int r, int spread, int alpha);
void cv_circle_alpha(Canvas *c, int cx, int cy, int r, rd_color col, int alpha);
void cv_circle(Canvas *c, int cx, int cy, int r, rd_color col);
void cv_ring_alpha(Canvas *c, int cx, int cy, int r, int thick, rd_color col, int alpha);
void cv_line_alpha(Canvas *c, int x0, int y0, int x1, int y1, int thick, rd_color col, int alpha);
void cv_poly_line(Canvas *c, const int *pts, int npts, int thick, rd_color col, int alpha);
void cv_draw_icon(Canvas *c, int kind, int x, int y, int size);

int rd_fonts_init(RApp *a);
int rd_text_width(RApp *a, int font, const char *s);
int rd_text_width_n(RApp *a, int font, const char *s, int n);
int rd_text_height(const RApp *a, int font);
int rd_text_ascent(const RApp *a, int font);
void rd_text_draw(Canvas *c, RApp *a, int font, int x, int baseline, const char *s, rd_color col, int alpha);
void rd_text_draw_n(Canvas *c, RApp *a, int font, int x, int baseline, const char *s, int n, rd_color col, int alpha);
void rd_text_draw_center(Canvas *c, RApp *a, int font, int cx, int baseline, const char *s, rd_color col, int alpha);

void rd_present(RApp *a, Window win, Canvas *c);
void rd_localtime(time_t t, struct tm *out);

/* icon kinds */
#define ICON_FOLDER 1
#define ICON_FILE 2
#define ICON_TERMINAL 3
#define ICON_EDITOR 4
#define ICON_INFO 5
#define ICON_MENU 6
#define ICON_HOME 7
#define ICON_FILES 8
#define ICON_VI 9
#define ICON_TRASH 10
#define ICON_APP 11
#define ICON_CALC 12
#define ICON_CLOCK 13
#define ICON_PROC 14
#define ICON_IMG 15
#define ICON_DISK 16
#define ICON_SETTINGS 17
#define ICON_PKG 18
#define ICON_SHOT 19

#endif
