/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/ude_fb.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ude/ude_font.h"

static bool ude_pixel_format_is_valid(ude_pixel_format format)
{
    return format == UDE_PIXEL_FORMAT_RGB888 || format == UDE_PIXEL_FORMAT_RGB565;
}

static int ude_pixel_format_bytes(ude_pixel_format format)
{
    return format == UDE_PIXEL_FORMAT_RGB565 ? 2 : 3;
}

static uint8_t *ude_fb_pixel_address(const ude_framebuffer *framebuffer, int x, int y)
{
    return framebuffer->pixels + (size_t)y * (size_t)framebuffer->pitch +
           (size_t)x * (size_t)framebuffer->bytes_per_pixel;
}

static ude_rect ude_fb_visible_rectangle(const ude_framebuffer *framebuffer, ude_rect rectangle)
{
    int64_t start_x;
    int64_t start_y;
    int64_t end_x;
    int64_t end_y;

    if (ude_rect_is_empty(rectangle))
        return ude_rect_make(0, 0, 0, 0);

    start_x = rectangle.x;
    start_y = rectangle.y;
    end_x = (int64_t)rectangle.x + rectangle.width;
    end_y = (int64_t)rectangle.y + rectangle.height;

    if (start_x < 0)
        start_x = 0;
    if (start_y < 0)
        start_y = 0;
    if (end_x > framebuffer->width)
        end_x = framebuffer->width;
    if (end_y > framebuffer->height)
        end_y = framebuffer->height;

    if (end_x <= start_x || end_y <= start_y)
        return ude_rect_make(0, 0, 0, 0);

    return ude_rect_make((int32_t)start_x, (int32_t)start_y, (int32_t)(end_x - start_x),
                         (int32_t)(end_y - start_y));
}

static void ude_fb_store_pixel(ude_framebuffer *framebuffer, int x, int y, ude_color color)
{
    uint8_t *address = ude_fb_pixel_address(framebuffer, x, y);

    if (framebuffer->format == UDE_PIXEL_FORMAT_RGB565) {
        uint16_t value = (uint16_t)(((uint16_t)(color.red >> 3) << 11) |
                                    ((uint16_t)(color.green >> 2) << 5) |
                                    (uint16_t)(color.blue >> 3));
        address[0] = (uint8_t)(value & 0xFF);
        address[1] = (uint8_t)(value >> 8);
        return;
    }

    address[0] = color.red;
    address[1] = color.green;
    address[2] = color.blue;
}

bool ude_fb_create(ude_framebuffer *framebuffer, int width, int height, ude_pixel_format format)
{
    size_t allocation_size;
    size_t bytes_per_pixel;
    size_t row_bytes;
    size_t pixel_count;

    if (framebuffer == NULL || width <= 0 || height <= 0 || !ude_pixel_format_is_valid(format))
        return false;

    bytes_per_pixel = (size_t)ude_pixel_format_bytes(format);
    if ((size_t)width > (size_t)INT32_MAX / bytes_per_pixel)
        return false;

    row_bytes = (size_t)width * bytes_per_pixel;
    if (row_bytes > (size_t)INT32_MAX)
        return false;

    pixel_count = (size_t)width * (size_t)height;
    if ((size_t)height != 0 && pixel_count / (size_t)height != (size_t)width)
        return false;

    if (pixel_count > SIZE_MAX / bytes_per_pixel)
        return false;

    allocation_size = pixel_count * bytes_per_pixel;
    memset(framebuffer, 0, sizeof(*framebuffer));
    framebuffer->pixels = (uint8_t *)calloc(1, allocation_size);
    if (framebuffer->pixels == NULL)
        return false;

    framebuffer->width = width;
    framebuffer->height = height;
    framebuffer->pitch = (int)row_bytes;
    framebuffer->bytes_per_pixel = (int)bytes_per_pixel;
    framebuffer->format = format;
    framebuffer->owns_pixels = true;
    return true;
}

bool ude_fb_wrap(ude_framebuffer *framebuffer, void *pixels, int width, int height, int pitch,
                 ude_pixel_format format)
{
    int minimum_pitch;

    if (framebuffer == NULL || pixels == NULL || width <= 0 || height <= 0 ||
        !ude_pixel_format_is_valid(format))
        return false;

    if (width > INT32_MAX / ude_pixel_format_bytes(format))
        return false;

    minimum_pitch = width * ude_pixel_format_bytes(format);
    if (pitch < minimum_pitch)
        return false;

    memset(framebuffer, 0, sizeof(*framebuffer));
    framebuffer->pixels = (uint8_t *)pixels;
    framebuffer->width = width;
    framebuffer->height = height;
    framebuffer->pitch = pitch;
    framebuffer->bytes_per_pixel = ude_pixel_format_bytes(format);
    framebuffer->format = format;
    framebuffer->owns_pixels = false;
    return true;
}

void ude_fb_destroy(ude_framebuffer *framebuffer)
{
    if (framebuffer == NULL)
        return;

    if (framebuffer->owns_pixels)
        free(framebuffer->pixels);

    memset(framebuffer, 0, sizeof(*framebuffer));
}

void ude_fb_put_pixel(ude_framebuffer *framebuffer, int x, int y, ude_color color)
{
    if (framebuffer == NULL || framebuffer->pixels == NULL)
        return;

    if (x < 0 || y < 0 || x >= framebuffer->width || y >= framebuffer->height)
        return;

    ude_fb_store_pixel(framebuffer, x, y, color);
}

bool ude_fb_get_pixel(const ude_framebuffer *framebuffer, int x, int y, ude_color *color)
{
    const uint8_t *address;

    if (framebuffer == NULL || framebuffer->pixels == NULL || color == NULL)
        return false;

    if (x < 0 || y < 0 || x >= framebuffer->width || y >= framebuffer->height)
        return false;

    address = ude_fb_pixel_address(framebuffer, x, y);
    if (framebuffer->format == UDE_PIXEL_FORMAT_RGB565) {
        uint16_t value = (uint16_t)(address[0] | ((uint16_t)address[1] << 8));
        color->red = (uint8_t)(((value >> 11) & 0x1F) << 3);
        color->green = (uint8_t)(((value >> 5) & 0x3F) << 2);
        color->blue = (uint8_t)((value & 0x1F) << 3);
        return true;
    }

    color->red = address[0];
    color->green = address[1];
    color->blue = address[2];
    return true;
}

void ude_fb_clear(ude_framebuffer *framebuffer, ude_color color)
{
    if (framebuffer == NULL)
        return;

    ude_fb_fill_rect(framebuffer, ude_rect_make(0, 0, framebuffer->width, framebuffer->height),
                     color);
}

void ude_fb_fill_rect(ude_framebuffer *framebuffer, ude_rect rectangle, ude_color color)
{
    ude_rect visible;

    if (framebuffer == NULL || framebuffer->pixels == NULL || ude_rect_is_empty(rectangle))
        return;

    visible = ude_fb_visible_rectangle(framebuffer, rectangle);
    if (ude_rect_is_empty(visible))
        return;

    if (framebuffer->format == UDE_PIXEL_FORMAT_RGB565) {
        uint16_t value = (uint16_t)(((uint16_t)(color.red >> 3) << 11) |
                                    ((uint16_t)(color.green >> 2) << 5) |
                                    (uint16_t)(color.blue >> 3));
        uint8_t low = (uint8_t)(value & 0xFFU);
        uint8_t high = (uint8_t)(value >> 8);

        for (int y = visible.y; y < visible.y + visible.height; y++) {
            uint8_t *row = framebuffer->pixels + (size_t)y * framebuffer->pitch +
                           (size_t)visible.x * 2U;
            for (int x = 0; x < visible.width; x++) {
                row[x * 2] = low;
                row[x * 2 + 1] = high;
            }
        }
        return;
    }

    for (int y = visible.y; y < visible.y + visible.height; y++) {
        uint8_t *row = framebuffer->pixels + (size_t)y * framebuffer->pitch +
                       (size_t)visible.x * 3U;
        int filled = 1;

        row[0] = color.red;
        row[1] = color.green;
        row[2] = color.blue;
        while (filled * 2 <= visible.width) {
            memcpy(row + (size_t)filled * 3U, row, (size_t)filled * 3U);
            filled *= 2;
        }
        if (filled < visible.width) {
            memcpy(row + (size_t)filled * 3U, row, (size_t)(visible.width - filled) * 3U);
        }
    }
}

void ude_fb_fill_rect_clipped(ude_framebuffer *framebuffer, ude_rect area, ude_rect clip,
                              ude_color color)
{
    ude_rect visible = ude_rect_intersection(area, clip);

    if (ude_rect_is_empty(visible))
        return;

    ude_fb_fill_rect(framebuffer, visible, color);
}

static uint8_t ude_blend_channel(uint8_t source, uint8_t destination, unsigned int alpha)
{
    unsigned int value = (unsigned int)source * alpha +
                         (unsigned int)destination * (255U - alpha);
    return (uint8_t)((value + 1U + (value >> 8)) >> 8);
}

void ude_fb_blend_rect(ude_framebuffer *framebuffer, ude_rect rectangle, ude_color color,
                       uint8_t alpha)
{
    ude_rect visible;

    if (framebuffer == NULL || framebuffer->pixels == NULL || ude_rect_is_empty(rectangle))
        return;

    if (alpha == 0)
        return;

    if (alpha == 255) {
        ude_fb_fill_rect(framebuffer, rectangle, color);
        return;
    }

    visible = ude_fb_visible_rectangle(framebuffer, rectangle);
    if (ude_rect_is_empty(visible))
        return;

    if (framebuffer->format == UDE_PIXEL_FORMAT_RGB565) {
        for (int y = visible.y; y < visible.y + visible.height; y++) {
            uint8_t *row = framebuffer->pixels + (size_t)y * framebuffer->pitch +
                           (size_t)visible.x * 2U;
            for (int x = 0; x < visible.width; x++) {
                uint16_t value = (uint16_t)(row[x * 2] | ((uint16_t)row[x * 2 + 1] << 8));
                ude_color existing;
                ude_color blended;
                uint16_t packed;

                existing.red = (uint8_t)(((value >> 11) & 0x1FU) << 3);
                existing.green = (uint8_t)(((value >> 5) & 0x3FU) << 2);
                existing.blue = (uint8_t)((value & 0x1FU) << 3);
                blended.red = ude_blend_channel(color.red, existing.red, alpha);
                blended.green = ude_blend_channel(color.green, existing.green, alpha);
                blended.blue = ude_blend_channel(color.blue, existing.blue, alpha);
                packed = (uint16_t)(((uint16_t)(blended.red >> 3) << 11) |
                                    ((uint16_t)(blended.green >> 2) << 5) |
                                    (uint16_t)(blended.blue >> 3));
                row[x * 2] = (uint8_t)(packed & 0xFFU);
                row[x * 2 + 1] = (uint8_t)(packed >> 8);
            }
        }
        return;
    }

    for (int y = visible.y; y < visible.y + visible.height; y++) {
        uint8_t *row = framebuffer->pixels + (size_t)y * framebuffer->pitch +
                       (size_t)visible.x * 3U;
        for (int x = 0; x < visible.width; x++) {
            row[x * 3] = ude_blend_channel(color.red, row[x * 3], alpha);
            row[x * 3 + 1] = ude_blend_channel(color.green, row[x * 3 + 1], alpha);
            row[x * 3 + 2] = ude_blend_channel(color.blue, row[x * 3 + 2], alpha);
        }
    }
}

void ude_fb_fill_gradient(ude_framebuffer *framebuffer, ude_rect rectangle, ude_color top,
                          ude_color bottom)
{
    ude_rect visible;
    int height;

    if (framebuffer == NULL || ude_rect_is_empty(rectangle))
        return;

    visible = ude_fb_visible_rectangle(framebuffer, rectangle);
    if (ude_rect_is_empty(visible))
        return;

    height = rectangle.height > 1 ? rectangle.height - 1 : 1;
    for (int y = visible.y; y < visible.y + visible.height; y++) {
        int relative_y = y - rectangle.y;
        uint8_t red = (uint8_t)((int)top.red +
                                ((int)bottom.red - (int)top.red) * relative_y / height);
        uint8_t green = (uint8_t)((int)top.green +
                                  ((int)bottom.green - (int)top.green) * relative_y / height);
        uint8_t blue = (uint8_t)((int)top.blue +
                                 ((int)bottom.blue - (int)top.blue) * relative_y / height);

        ude_fb_draw_hline(framebuffer, visible.x, y, visible.width,
                          (ude_color){red, green, blue});
    }
}

void ude_fb_draw_hline(ude_framebuffer *framebuffer, int x, int y, int length, ude_color color)
{
    ude_fb_fill_rect(framebuffer, ude_rect_make(x, y, length, 1), color);
}

void ude_fb_draw_vline(ude_framebuffer *framebuffer, int x, int y, int length, ude_color color)
{
    ude_fb_fill_rect(framebuffer, ude_rect_make(x, y, 1, length), color);
}

void ude_fb_draw_outline(ude_framebuffer *framebuffer, ude_rect rectangle, int thickness,
                         ude_color color)
{
    ude_rect visible;

    if (framebuffer == NULL || ude_rect_is_empty(rectangle))
        return;

    if (thickness < 1)
        thickness = 1;

    visible = ude_fb_visible_rectangle(framebuffer, rectangle);
    if (ude_rect_is_empty(visible))
        return;

    if (thickness > visible.height)
        thickness = visible.height;
    if (thickness > visible.width)
        thickness = visible.width;

    ude_fb_fill_rect(framebuffer,
                     ude_rect_make(visible.x, visible.y, visible.width, thickness), color);
    ude_fb_fill_rect(framebuffer,
                     ude_rect_make(visible.x, visible.y + visible.height - thickness,
                                   visible.width, thickness),
                     color);
    ude_fb_fill_rect(framebuffer, ude_rect_make(visible.x, visible.y, thickness, visible.height),
                     color);
    ude_fb_fill_rect(framebuffer,
                     ude_rect_make(visible.x + visible.width - thickness, visible.y, thickness,
                                   visible.height),
                     color);
}

void ude_fb_draw_char(ude_framebuffer *framebuffer, int x, int y, char character, ude_color color,
                      int scale, ude_rect clip)
{
    uint8_t rows[UDE_FONT_GLYPH_HEIGHT];

    if (scale < 1)
        scale = 1;

    if (!ude_font_get_glyph(character, rows))
        return;

    for (int row = 0; row < UDE_FONT_GLYPH_HEIGHT; row++) {
        int column = 0;
        uint8_t bits = rows[row];

        while (column < UDE_FONT_GLYPH_WIDTH) {
            int run;

            if ((bits & (uint8_t)(1U << (UDE_FONT_GLYPH_WIDTH - 1 - column))) == 0) {
                column++;
                continue;
            }
            run = 1;
            while (column + run < UDE_FONT_GLYPH_WIDTH &&
                   (bits & (uint8_t)(1U << (UDE_FONT_GLYPH_WIDTH - 1 - column - run))) != 0) {
                run++;
            }
            ude_fb_fill_rect_clipped(framebuffer,
                                     ude_rect_make(x + column * scale, y + row * scale,
                                                   run * scale, scale),
                                     clip, color);
            column += run;
        }
    }
}

void ude_fb_draw_text(ude_framebuffer *framebuffer, int x, int y, const char *text,
                      ude_color color, int scale, ude_rect clip)
{
    int cursor_x = x;
    int advance;

    if (text == NULL)
        return;

    advance = ude_font_advance(scale);
    for (int index = 0; text[index] != '\0'; index++) {
        ude_fb_draw_char(framebuffer, cursor_x, y, text[index], color, scale, clip);
        cursor_x += advance;
    }
}

uint32_t ude_fb_checksum(const ude_framebuffer *framebuffer)
{
    uint32_t hash = 2166136261U;
    size_t row_bytes;

    if (framebuffer == NULL || framebuffer->pixels == NULL)
        return 0;

    row_bytes = (size_t)framebuffer->width * (size_t)framebuffer->bytes_per_pixel;
    for (int y = 0; y < framebuffer->height; y++) {
        const uint8_t *row = framebuffer->pixels + (size_t)y * (size_t)framebuffer->pitch;

        for (size_t index = 0; index < row_bytes; index++) {
            hash ^= row[index];
            hash *= 16777619U;
        }
    }

    return hash;
}

bool ude_fb_write_ppm(const ude_framebuffer *framebuffer, const char *path)
{
    FILE *output;
    int written;

    if (framebuffer == NULL || framebuffer->pixels == NULL || path == NULL)
        return false;

    output = fopen(path, "wb");
    if (output == NULL)
        return false;

    written = fprintf(output, "P6\n%d %d\n255\n", framebuffer->width, framebuffer->height);
    if (written < 0) {
        fclose(output);
        return false;
    }

    for (int y = 0; y < framebuffer->height; y++) {
        for (int x = 0; x < framebuffer->width; x++) {
            ude_color color;

            if (!ude_fb_get_pixel(framebuffer, x, y, &color)) {
                fclose(output);
                return false;
            }

            if (fputc(color.red, output) == EOF || fputc(color.green, output) == EOF ||
                fputc(color.blue, output) == EOF) {
                fclose(output);
                return false;
            }
        }
    }

    return fclose(output) == 0;
}
