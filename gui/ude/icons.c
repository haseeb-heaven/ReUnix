/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/ude_icons.h"

#include <string.h>

static const ude_icon_theme icon_themes[] = {
    {"ReUnix", {0x38, 0xbd, 0xf8}, {0x94, 0xa3, 0xb8}, 0},
    {"Monochrome", {0xc9, 0xd3, 0xdf}, {0x64, 0x74, 0x8b}, 1},
    {"Warm", {0xf5, 0x9e, 0x0b}, {0xa8, 0x55, 0xf7}, 2},
};

/*
 * 12x12 pixel-art icons. '#' uses the primary colour, '+' the secondary
 * colour and '.' is transparent. ude_icon_draw scales and centres them.
 */
static const char *const icon_bitmaps[UDE_ICON_COUNT][UDE_ICON_GRID] = {
    /* APPS */
    {"............", ".#####.#####", ".#####.#####", ".#####.#####", ".#####.#####",
     "............", ".#####.#####", ".#####.#####", ".#####.#####", ".#####.#####",
     "............", "............"},
    /* TERMINAL */
    {"............", ".##########.", ".#........#.", ".#.##.....#.", ".#..#.....#.",
     ".#.##.....#.", ".#........#.", ".#........#.", ".##########.", "............",
     "............", "............"},
    /* FILES */
    {"............", "............", ".#####......", ".#....#.....", ".#....######",
     ".#.........#", ".#.........#", ".#.........#", ".#.........#", ".###########",
     "............", "............"},
    /* EDITOR */
    {"............", ".##########.", ".#........#.", ".#.######.#.", ".#........#.",
     ".#.######.#.", ".#........#.", ".#.####...#.", ".#........#.", ".##########.",
     "............", "............"},
    /* SETTINGS */
    {"....####....", "..#.####.#..", "..########..", "...######...", "###..##..###",
     "###..##..###", "...######...", "..########..", "..#.####.#..", "....####....",
     "............", "............"},
    /* MONITOR */
    {"............", ".##########.", ".#........#.", ".#.######.#.", ".#........#.",
     ".##########.", ".....##.....", ".....##.....", "...######...", "............",
     "............", "............"},
    /* GAMES */
    {"............", "............", "..########..", ".#........#.", ".#.##.##..#.",
     ".#........#.", ".#.##.##..#.", ".#........#.", "..########..", "............",
     "............", "............"},
    /* PAINT */
    {"............", "........##..", ".......####.", "......####..", ".....####...",
     "....####....", "...####.....", "..####......", ".####.......", ".###........",
     "..#.........", "............"},
    /* TRASH */
    {"............", "...####.....", "............", ".##########.", ".#........#.",
     ".#.#.##.#.#.", ".#.#.##.#.#.", ".#.#.##.#.#.", ".#........#.", "..########..",
     "............", "............"},
    /* SEARCH */
    {"............", "...####.....", "..#....#....", ".#......#...", ".#......#...",
     ".#......#...", "..#....#....", "...####.#...", "........#...", ".........#..",
     "............", "............"},
    /* BELL */
    {"............", ".....###....", "....#...#...", "....#...#...", "....#...#...",
     "....#...#...", "....#...#...", "...#######..", "............", "....#####...",
     "............", "............"},
    /* CLIPBOARD */
    {"............", "...####.....", "..#....#....", "..######....", "..#....#....",
     "..#....#....", "..#....#....", "..#....#....", "..#....#....", "..######....",
     "............", "............"},
    /* CLOCK */
    {"............", "...####.....", "..#....#....", ".#...#..#...", ".#...#..#...",
     ".#...##.#...", ".#......#...", "..#....#....", "...####.....", "............",
     "............", "............"},
    /* POWER */
    {"............", ".....##.....", "..#..##..#..", ".#...##...#.", ".#........#.",
     ".#........#.", ".#........#.", "..#......#..", "...######...", "............",
     "............", "............"},
    /* USER */
    {"............", "....####....", "...#....#...", "...#....#...", "....####....",
     "............", "..########..", ".#........#.", ".#........#.", ".#........#.",
     "............", "............"},
    /* THEME */
    {"............", "...####.....", "..#....+....", ".#..........", ".#....+.....",
     ".#..........", "..#....+....", "...####.....", "............", "............",
     "............", "............"},
};

const ude_icon_theme *ude_icon_theme_at(int index)
{
    if (index < 0 || index >= ude_icon_theme_count())
        return NULL;
    return &icon_themes[index];
}

int ude_icon_theme_count(void)
{
    return (int)(sizeof(icon_themes) / sizeof(icon_themes[0]));
}

const ude_icon_theme *ude_icon_theme_by_name(const char *name)
{
    if (name == NULL)
        return NULL;
    for (int index = 0; index < ude_icon_theme_count(); index++) {
        if (strcmp(icon_themes[index].name, name) == 0)
            return &icon_themes[index];
    }
    return NULL;
}

ude_color ude_icon_theme_color(const ude_icon_theme *theme, ude_color base, int identifier)
{
    if (theme == NULL)
        return base;

    if (theme->style == 1) {
        unsigned int luminance = (unsigned int)base.red * 30U + (unsigned int)base.green * 59U +
                                 (unsigned int)base.blue * 11U;
        unsigned int level = luminance / 100U;
        if ((identifier & 1) != 0)
            level = 210U - level / 3U;
        else
            level = 120U + level / 4U;
        if (level > 255U)
            level = 255U;
        return (ude_color){(uint8_t)level, (uint8_t)level, (uint8_t)level};
    }

    if (theme->style == 2) {
        return (ude_color){(uint8_t)(((unsigned int)base.red + 40U + theme->accent.red) / 2U),
                           (uint8_t)(((unsigned int)base.green + theme->accent.green) / 2U),
                           (uint8_t)(((unsigned int)base.blue + 12U) / 2U)};
    }

    return base;
}

void ude_icon_draw(ude_framebuffer *framebuffer, ude_icon_kind kind, ude_rect bounds,
                   ude_color primary, ude_color secondary)
{
    const char *const *rows;
    int scale;
    int origin_x;
    int origin_y;

    if (framebuffer == NULL || kind < 0 || kind >= UDE_ICON_COUNT ||
        bounds.width <= 0 || bounds.height <= 0) {
        return;
    }
    rows = icon_bitmaps[kind];
    scale = bounds.width / UDE_ICON_GRID;
    if (bounds.height / UDE_ICON_GRID < scale) {
        scale = bounds.height / UDE_ICON_GRID;
    }
    if (scale < 1) {
        scale = 1;
    }
    origin_x = bounds.x + (bounds.width - UDE_ICON_GRID * scale) / 2;
    origin_y = bounds.y + (bounds.height - UDE_ICON_GRID * scale) / 2;

    for (int row = 0; row < UDE_ICON_GRID; row++) {
        int column = 0;
        while (column < UDE_ICON_GRID && rows[row][column] != '\0') {
            char cell = rows[row][column];
            int run = 1;

            while (column + run < UDE_ICON_GRID && rows[row][column + run] == cell) {
                run++;
            }
            if (cell != '.') {
                ude_fb_fill_rect(framebuffer,
                                 ude_rect_make(origin_x + column * scale,
                                               origin_y + row * scale, run * scale, scale),
                                 cell == '+' ? secondary : primary);
            }
            column += run;
        }
    }
}
