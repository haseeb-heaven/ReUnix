/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_ICONS_H
#define UDE_ICONS_H

#include "ude/ude_fb.h"
#include "ude/ude_types.h"

#define UDE_ICON_THEME_COUNT 3
#define UDE_ICON_GRID 12

typedef struct ude_icon_theme {
    const char *name;
    ude_color accent;
    ude_color muted;
    int style;
} ude_icon_theme;

typedef enum ude_icon_kind {
    UDE_ICON_APPS = 0,
    UDE_ICON_TERMINAL,
    UDE_ICON_FILES,
    UDE_ICON_EDITOR,
    UDE_ICON_SETTINGS,
    UDE_ICON_MONITOR,
    UDE_ICON_GAMES,
    UDE_ICON_PAINT,
    UDE_ICON_TRASH,
    UDE_ICON_SEARCH,
    UDE_ICON_BELL,
    UDE_ICON_CLIPBOARD,
    UDE_ICON_CLOCK,
    UDE_ICON_POWER,
    UDE_ICON_USER,
    UDE_ICON_THEME,
    UDE_ICON_COUNT
} ude_icon_kind;

const ude_icon_theme *ude_icon_theme_at(int index);
const ude_icon_theme *ude_icon_theme_by_name(const char *name);
ude_color ude_icon_theme_color(const ude_icon_theme *theme, ude_color base, int identifier);
int ude_icon_theme_count(void);

/* Draw a scalable icon centred inside bounds. '#' pixels use primary,
 * '+' pixels use secondary, '.' pixels are transparent. */
void ude_icon_draw(ude_framebuffer *framebuffer, ude_icon_kind kind, ude_rect bounds,
                   ude_color primary, ude_color secondary);

#endif
