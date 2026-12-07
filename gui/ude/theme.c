/* ReUnix project code; not part of original Research Unix V7. */

#include "ude/ude_theme.h"

static const ude_theme dark_theme = {
    .name = "Midnight",
    .desktop_top = {24, 38, 66},
    .desktop_bottom = {8, 14, 28},
    .desktop_glow = {64, 120, 170},
    .panel_background = {16, 22, 34},
    .panel_text = {224, 232, 240},
    .panel_text_muted = {148, 160, 178},
    .window_background = {238, 241, 246},
    .window_border = {22, 28, 40},
    .window_border_inactive = {92, 104, 124},
    .title_background = {38, 58, 92},
    .title_background_inactive = {92, 104, 124},
    .title_text = {244, 248, 255},
    .text = {28, 34, 44},
    .text_muted = {96, 106, 122},
    .accent = {96, 164, 220},
    .accent_text = {12, 20, 32},
    .button = {205, 216, 230},
    .button_hover = {186, 204, 224},
    .button_pressed = {166, 190, 216},
    .field = {252, 253, 255},
    .field_text = {24, 30, 40},
    .menu_background = {246, 248, 252},
    .menu_hover = {190, 214, 238},
    .icon_tile = {56, 86, 128},
    .panel_height = 28,
    .title_height = 22,
    .border_width = 1,
};

static const ude_theme light_theme = {
    .name = "Paper",
    .desktop_top = {126, 178, 206},
    .desktop_bottom = {58, 108, 142},
    .desktop_glow = {210, 234, 244},
    .panel_background = {244, 246, 249},
    .panel_text = {32, 40, 52},
    .panel_text_muted = {104, 114, 128},
    .window_background = {250, 251, 253},
    .window_border = {54, 66, 84},
    .window_border_inactive = {150, 160, 174},
    .title_background = {72, 112, 156},
    .title_background_inactive = {160, 170, 184},
    .title_text = {252, 253, 255},
    .text = {28, 34, 44},
    .text_muted = {104, 112, 126},
    .accent = {42, 116, 176},
    .accent_text = {248, 252, 255},
    .button = {222, 230, 240},
    .button_hover = {204, 218, 232},
    .button_pressed = {178, 198, 220},
    .field = {255, 255, 255},
    .field_text = {24, 30, 40},
    .menu_background = {252, 253, 255},
    .menu_hover = {204, 222, 240},
    .icon_tile = {92, 140, 180},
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
