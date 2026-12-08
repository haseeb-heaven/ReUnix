/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_STYLE_H
#define UDE_STYLE_H

#include <stdbool.h>

#include "ude/ude_types.h"

/*
 * UDE design tokens. The desktop is drawn on a 5x7 bitmap font and a
 * software framebuffer, so the system is deliberately flat: a small spacing
 * scale, two corner treatments, and three elevation levels.
 */

#define UDE_SPACE_1 4
#define UDE_SPACE_2 8
#define UDE_SPACE_3 12
#define UDE_SPACE_4 16
#define UDE_SPACE_5 24

#define UDE_RADIUS_SMALL 2
#define UDE_RADIUS_MEDIUM 4

#define UDE_FONT_BODY 1
#define UDE_FONT_TITLE 1
#define UDE_FONT_DISPLAY 2

#define UDE_ELEVATION_FLAT 0
#define UDE_ELEVATION_RAISED 1
#define UDE_ELEVATION_OVERLAY 2

#define UDE_COMPACT_WIDTH 720

typedef struct ude_style_metrics {
    int panel_height;
    int title_height;
    int dock_height;
    int item_gap;
    int content_padding;
    int control_height;
} ude_style_metrics;

const ude_style_metrics *ude_style_metrics_default(void);
const ude_style_metrics *ude_style_metrics_for_width(int width);
uint8_t ude_style_shadow_alpha(int elevation);
bool ude_style_is_compact(int width);

#endif
