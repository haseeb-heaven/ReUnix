/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/ude_style.h"

static const ude_style_metrics regular_metrics = {
    .panel_height = 28,
    .title_height = 24,
    .dock_height = 36,
    .item_gap = 4,
    .content_padding = 12,
    .control_height = 24,
};

static const ude_style_metrics compact_metrics = {
    .panel_height = 24,
    .title_height = 20,
    .dock_height = 30,
    .item_gap = 2,
    .content_padding = 8,
    .control_height = 20,
};

bool ude_style_is_compact(int width)
{
    return width < UDE_COMPACT_WIDTH;
}

const ude_style_metrics *ude_style_metrics_for_width(int width)
{
    return ude_style_is_compact(width) ? &compact_metrics : &regular_metrics;
}

const ude_style_metrics *ude_style_metrics_default(void)
{
    return &regular_metrics;
}

uint8_t ude_style_shadow_alpha(int elevation)
{
    switch (elevation) {
    case UDE_ELEVATION_RAISED:
        return 70U;
    case UDE_ELEVATION_OVERLAY:
        return 110U;
    default:
        return 0U;
    }
}
