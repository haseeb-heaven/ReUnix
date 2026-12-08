/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_FB_H
#define UDE_FB_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ude/ude_types.h"

typedef enum ude_pixel_format {
    UDE_PIXEL_FORMAT_RGB888 = 0,
    UDE_PIXEL_FORMAT_RGB565 = 1
} ude_pixel_format;

typedef struct ude_framebuffer {
    uint8_t *pixels;
    int width;
    int height;
    int pitch;
    int bytes_per_pixel;
    ude_pixel_format format;
    bool owns_pixels;
} ude_framebuffer;

bool ude_fb_create(ude_framebuffer *framebuffer, int width, int height, ude_pixel_format format);
bool ude_fb_wrap(ude_framebuffer *framebuffer, void *pixels, int width, int height, int pitch,
                 ude_pixel_format format);
void ude_fb_destroy(ude_framebuffer *framebuffer);

void ude_fb_put_pixel(ude_framebuffer *framebuffer, int x, int y, ude_color color);
bool ude_fb_get_pixel(const ude_framebuffer *framebuffer, int x, int y, ude_color *color);
void ude_fb_clear(ude_framebuffer *framebuffer, ude_color color);
void ude_fb_fill_rect(ude_framebuffer *framebuffer, ude_rect rectangle, ude_color color);
void ude_fb_blend_rect(ude_framebuffer *framebuffer, ude_rect rectangle, ude_color color,
                       uint8_t alpha);
void ude_fb_fill_gradient(ude_framebuffer *framebuffer, ude_rect rectangle, ude_color top,
                          ude_color bottom);
void ude_fb_draw_hline(ude_framebuffer *framebuffer, int x, int y, int length, ude_color color);
void ude_fb_draw_vline(ude_framebuffer *framebuffer, int x, int y, int length, ude_color color);
void ude_fb_draw_outline(ude_framebuffer *framebuffer, ude_rect rectangle, int thickness,
                         ude_color color);
void ude_fb_fill_rect_clipped(ude_framebuffer *framebuffer, ude_rect area, ude_rect clip,
                              ude_color color);
void ude_fb_draw_char(ude_framebuffer *framebuffer, int x, int y, char character, ude_color color,
                      int scale, ude_rect clip);
void ude_fb_draw_text(ude_framebuffer *framebuffer, int x, int y, const char *text,
                      ude_color color, int scale, ude_rect clip);
uint32_t ude_fb_checksum(const ude_framebuffer *framebuffer);
bool ude_fb_write_ppm(const ude_framebuffer *framebuffer, const char *path);

#endif
