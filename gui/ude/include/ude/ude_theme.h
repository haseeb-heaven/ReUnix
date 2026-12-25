/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_THEME_H
#define UDE_THEME_H

#include <stdbool.h>

#include "ude/ude_types.h"

#define UDE_THEME_MAX 8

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
    int corner_radius;
} ude_theme;

/* Registry of built-in themes. Index 0 is the default dark theme ("Midnight")
 * and index 1 is the default light theme ("Paper"); the remaining entries add
 * KDE-inspired palettes that can be selected from the Settings centre. */
int ude_theme_count(void);
const ude_theme *ude_theme_at(int index);
int ude_theme_index_of(const ude_theme *theme);
const ude_theme *ude_theme_by_name(const char *name);
bool ude_theme_is_dark(const ude_theme *theme);
const ude_theme *ude_theme_cycle(const ude_theme *theme, int direction);

const ude_theme *ude_theme_dark(void);
const ude_theme *ude_theme_light(void);

/* Default KDE-style Breeze palettes. Breeze Dark is the desktop default. */
const ude_theme *ude_theme_breeze_dark(void);
const ude_theme *ude_theme_breeze_light(void);
ude_color ude_theme_breeze_accent(void);

#endif
