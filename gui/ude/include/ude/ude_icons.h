/* ReUnix project code; not part of original Research Unix V7. */

#ifndef UDE_ICONS_H
#define UDE_ICONS_H

#include "ude/ude_types.h"

#define UDE_ICON_THEME_COUNT 3

typedef struct ude_icon_theme {
    const char *name;
    ude_color accent;
    ude_color muted;
    int style;
} ude_icon_theme;

const ude_icon_theme *ude_icon_theme_at(int index);
const ude_icon_theme *ude_icon_theme_by_name(const char *name);
ude_color ude_icon_theme_color(const ude_icon_theme *theme, ude_color base, int identifier);
int ude_icon_theme_count(void);

#endif
