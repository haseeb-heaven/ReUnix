/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_CURSOR_H
#define UDE_CURSOR_H

#include <stdbool.h>
#include <stdint.h>

#define UDE_CURSOR_WIDTH 12
#define UDE_CURSOR_HEIGHT 16

typedef enum ude_cursor_shape {
    UDE_CURSOR_ARROW = 0,
    UDE_CURSOR_HAND,
    UDE_CURSOR_TEXT,
    UDE_CURSOR_MOVE,
    UDE_CURSOR_RESIZE_HORIZONTAL,
    UDE_CURSOR_RESIZE_VERTICAL,
    UDE_CURSOR_CROSSHAIR,
    UDE_CURSOR_SHAPE_COUNT
} ude_cursor_shape;

const char *const *ude_cursor_bitmap(ude_cursor_shape shape);
void ude_cursor_hotspot(ude_cursor_shape shape, int *hot_x, int *hot_y);
const char *ude_cursor_shape_name(ude_cursor_shape shape);

#endif
