/* ReUnix project code; not part of original Research Unix V7. */

#ifndef UDE_THEME_H
#define UDE_THEME_H

#include "ude/ude_types.h"

typedef struct ude_theme {
    const char *name;
    ude_color desktop_top;
    ude_color desktop_bottom;
    ude_color desktop_glow;
    ude_color panel_background;
    ude_color panel_text;
    ude_color panel_text_muted;
    ude_color window_background;
    ude_color window_border;
    ude_color window_border_inactive;
    ude_color title_background;
    ude_color title_background_inactive;
    ude_color title_text;
    ude_color text;
    ude_color text_muted;
    ude_color accent;
    ude_color accent_text;
    ude_color button;
    ude_color button_hover;
    ude_color button_pressed;
    ude_color field;
    ude_color field_text;
    ude_color menu_background;
    ude_color menu_hover;
    ude_color icon_tile;
    int panel_height;
    int title_height;
    int border_width;
} ude_theme;

const ude_theme *ude_theme_dark(void);
const ude_theme *ude_theme_light(void);

#endif
