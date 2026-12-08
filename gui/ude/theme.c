/* ReUnix project code; not part of original Research Unix V7. */

#include "ude/ude_theme.h"

static const ude_theme dark_theme = {
    .name = "Midnight",
    .desktop_top = {22, 34, 52},
    .desktop_bottom = {14, 18, 26},
    .desktop_glow = {42, 128, 196},
    .panel_background = {27, 30, 32},
    .panel_text = {239, 240, 241},
    .panel_text_muted = {161, 169, 177},
    .window_background = {35, 38, 41},
    .window_border = {61, 174, 233},
    .window_border_inactive = {58, 64, 70},
    .title_background = {49, 54, 59},
    .title_background_inactive = {35, 38, 41},
    .title_text = {239, 240, 241},
    .text = {239, 240, 241},
    .text_muted = {161, 169, 177},
    .accent = {61, 174, 233},
    .accent_text = {15, 19, 22},
    .button = {49, 54, 59},
    .button_hover = {61, 174, 233},
    .button_pressed = {41, 128, 185},
    .field = {27, 30, 32},
    .field_text = {239, 240, 241},
    .menu_background = {35, 38, 41},
    .menu_hover = {41, 128, 185},
    .icon_tile = {42, 54, 68},
    .panel_height = 28,
    .title_height = 24,
    .border_width = 1,
};

static const ude_theme light_theme = {
    .name = "Paper",
    .desktop_top = {72, 132, 188},
    .desktop_bottom = {36, 74, 118},
    .desktop_glow = {180, 218, 244},
    .panel_background = {239, 240, 241},
    .panel_text = {35, 38, 41},
    .panel_text_muted = {110, 118, 126},
    .window_background = {252, 252, 252},
    .window_border = {61, 174, 233},
    .window_border_inactive = {189, 195, 199},
    .title_background = {49, 54, 59},
    .title_background_inactive = {189, 195, 199},
    .title_text = {252, 252, 252},
    .text = {35, 38, 41},
    .text_muted = {110, 118, 126},
    .accent = {61, 174, 233},
    .accent_text = {252, 252, 252},
    .button = {239, 240, 241},
    .button_hover = {61, 174, 233},
    .button_pressed = {41, 128, 185},
    .field = {255, 255, 255},
    .field_text = {35, 38, 41},
    .menu_background = {252, 252, 252},
    .menu_hover = {147, 206, 233},
    .icon_tile = {61, 120, 174},
    .panel_height = 28,
    .title_height = 24,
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
