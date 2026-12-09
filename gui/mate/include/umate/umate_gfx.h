/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#ifndef UMATE_GFX_H
#define UMATE_GFX_H

#include <stdbool.h>
#include <stdint.h>

#define UMATE_SCREEN_W 1280
#define UMATE_SCREEN_H 720
#define UMATE_BAND_H 40

typedef struct umate_canvas {
    uint32_t *pixels;
    int width;
    int band_y;
    int band_h;
} umate_canvas;

void umate_fill_rect(umate_canvas *cv, int x, int y, int w, int h, uint32_t color);
void umate_frame_rect(umate_canvas *cv, int x, int y, int w, int h, uint32_t color);
void umate_draw_gradient_v(umate_canvas *cv, int x, int y, int w, int h,
                           uint32_t top, uint32_t bot);
void umate_draw_text(umate_canvas *cv, int x, int y, const char *text, uint32_t color);
void umate_draw_text_limited(umate_canvas *cv, int x, int y, const char *text,
                             int max_chars, uint32_t color);
void umate_draw_button(umate_canvas *cv, int x, int y, int w, int h,
                       const char *label, bool active, bool accent);
void umate_draw_icon(umate_canvas *cv, int x, int y, int size, const char *id);
void umate_draw_cursor(umate_canvas *cv, int mx, int my);
void umate_draw_wallpaper(umate_canvas *cv, int wall_idx);

#endif
