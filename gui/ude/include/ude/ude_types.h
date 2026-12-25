/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_TYPES_H
#define UDE_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define UDE_DEFAULT_SCREEN_WIDTH 800
#define UDE_DEFAULT_SCREEN_HEIGHT 600
#define UDE_MIN_SCREEN_WIDTH 320
#define UDE_MIN_SCREEN_HEIGHT 240

typedef struct ude_rect {
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
} ude_rect;

typedef struct ude_point {
    int32_t x;
    int32_t y;
} ude_point;

typedef struct ude_color {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
} ude_color;

static inline ude_rect ude_rect_make(int32_t x, int32_t y, int32_t width, int32_t height)
{
    ude_rect rectangle = {x, y, width, height};
    return rectangle;
}

static inline bool ude_rect_is_empty(ude_rect rectangle)
{
    return rectangle.width <= 0 || rectangle.height <= 0;
}

static inline bool ude_rect_contains(ude_rect rectangle, int32_t point_x, int32_t point_y)
{
    return point_x >= rectangle.x && point_y >= rectangle.y &&
           point_x < rectangle.x + rectangle.width &&
           point_y < rectangle.y + rectangle.height;
}

static inline bool ude_rects_intersect(ude_rect left, ude_rect right)
{
    return left.x < right.x + right.width &&
           right.x < left.x + left.width &&
           left.y < right.y + right.height &&
           right.y < left.y + left.height;
}

static inline ude_rect ude_rect_intersection(ude_rect left, ude_rect right)
{
    int32_t start_x = left.x > right.x ? left.x : right.x;
    int32_t start_y = left.y > right.y ? left.y : right.y;
    int32_t end_x = left.x + left.width < right.x + right.width
                        ? left.x + left.width
                        : right.x + right.width;
    int32_t end_y = left.y + left.height < right.y + right.height
                        ? left.y + left.height
                        : right.y + right.height;

    if (end_x <= start_x || end_y <= start_y)
        return ude_rect_make(0, 0, 0, 0);

    return ude_rect_make(start_x, start_y, end_x - start_x, end_y - start_y);
}

#endif
