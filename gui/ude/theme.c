/* ReUnix project code; not part of original Research Unix V7. */

#include "ude/ude_theme.h"

static const ude_theme dark_theme = {
    .name = "Midnight",
    .desktop_top = {15, 23, 42},
    .desktop_bottom = {7, 11, 22},
    .desktop_glow = {30, 64, 120},
    .panel_background = {15, 23, 42},
    .panel_text = {241, 245, 249},
    .panel_text_muted = {148, 163, 184},
    .window_background = {26, 34, 48},
    .window_border = {51, 65, 85},
    .window_border_inactive = {38, 48, 66},
    .title_background = {30, 41, 59},
    .title_background_inactive = {22, 30, 44},
    .title_text = {248, 250, 252},
    .text = {226, 232, 240},
    .text_muted = {148, 163, 184},
    .accent = {56, 189, 248},
    .accent_text = {12, 18, 30},
    .button = {45, 58, 78},
    .button_hover = {62, 78, 102},
    .button_pressed = {36, 48, 66},
    .field = {15, 23, 36},
    .field_text = {241, 245, 249},
    .menu_background = {24, 32, 46},
    .menu_hover = {48, 66, 94},
    .icon_tile = {34, 46, 68},
    .panel_height = 28,
    .title_height = 22,
    .border_width = 1,
};

static const ude_theme light_theme = {
    .name = "Paper",
    .desktop_top = {96, 152, 204},
    .desktop_bottom = {42, 86, 134},
    .desktop_glow = {190, 224, 246},
    .panel_background = {241, 245, 249},
    .panel_text = {15, 23, 42},
    .panel_text_muted = {100, 116, 139},
    .window_background = {248, 250, 252},
    .window_border = {148, 163, 184},
    .window_border_inactive = {203, 213, 225},
    .title_background = {51, 92, 148},
    .title_background_inactive = {148, 163, 184},
    .title_text = {248, 250, 252},
    .text = {15, 23, 42},
    .text_muted = {100, 116, 139},
    .accent = {14, 116, 204},
    .accent_text = {248, 250, 252},
    .button = {226, 232, 240},
    .button_hover = {203, 213, 225},
    .button_pressed = {186, 198, 214},
    .field = {255, 255, 255},
    .field_text = {15, 23, 42},
    .menu_background = {248, 250, 252},
    .menu_hover = {219, 234, 254},
    .icon_tile = {72, 120, 174},
    .panel_height = 28,
    .title_height = 22,
    .border_width = 1,
};

const ude_theme *ude_theme_dark(void)
{
    return &dark_theme;
}

const ude_theme *ude_theme_light(void)
{
    return &light_theme;
}
