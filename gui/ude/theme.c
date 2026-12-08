/* ReUnix project code; not part of original Research Unix V7. */

#include "ude/ude_theme.h"

static const ude_theme dark_theme = {
    .name = "Midnight",
    .desktop_top = {16, 24, 44},
    .desktop_bottom = {10, 16, 28},
    .desktop_glow = {46, 146, 214},
    .panel_background = {22, 26, 33},
    .panel_text = {239, 240, 241},
    .panel_text_muted = {152, 162, 174},
    .window_background = {30, 34, 42},
    .window_border = {56, 182, 255},
    .window_border_inactive = {52, 59, 70},
    .title_background = {38, 44, 54},
    .title_background_inactive = {28, 32, 39},
    .title_text = {239, 240, 241},
    .text = {239, 240, 241},
    .text_muted = {152, 162, 174},
    .accent = {56, 182, 255},
    .accent_text = {12, 18, 26},
    .button = {42, 48, 58},
    .button_hover = {56, 182, 255},
    .button_pressed = {41, 128, 185},
    .field = {22, 26, 33},
    .field_text = {239, 240, 241},
    .menu_background = {28, 33, 41},
    .menu_hover = {44, 118, 178},
    .icon_tile = {32, 42, 58},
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
