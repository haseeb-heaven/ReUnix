/* ReUnix project code; not part of original Research Unix V7.
 *
 * Central pure-C11 UDE theme palettes, built-in wallpaper catalog, and
 * wallpaper scaling geometry.
 */

#include <stddef.h>

#include "mw/mw_theme.h"

#define THEME_COUNT 4
#define WALLPAPER_COUNT 5

static const mw_theme_palette themes[THEME_COUNT] = {
    {
        "Breeze Dark",
        MW_COLOR_RGB(14, 22, 38),
        MW_COLOR_RGB(24, 42, 72),
        MW_COLOR_RGB(61, 174, 233),
        MW_COLOR_RGB(46, 178, 106),
        MW_COLOR_RGB(26, 31, 40),
        MW_COLOR_RGB(42, 50, 64),
        MW_COLOR_RGB(234, 238, 246),
        MW_COLOR_RGB(28, 35, 46),
        MW_COLOR_RGB(62, 76, 98),
        MW_COLOR_RGB(46, 54, 68),
        MW_COLOR_RGB(66, 78, 98),
        MW_COLOR_RGB(34, 40, 50),
        MW_COLOR_RGB(234, 238, 246),
        MW_COLOR_RGB(35, 38, 46),
        MW_COLOR_RGB(234, 238, 246),
        MW_COLOR_RGB(44, 49, 60),
        MW_COLOR_RGB(72, 82, 100),
        MW_COLOR_RGB(142, 156, 176),
        MW_COLOR_RGB(42, 122, 198),
        MW_COLOR_RGB(255, 255, 255)
    },
    {
        "Breeze Light",
        MW_COLOR_RGB(162, 198, 232),
        MW_COLOR_RGB(218, 234, 248),
        MW_COLOR_RGB(34, 124, 208),
        MW_COLOR_RGB(38, 162, 105),
        MW_COLOR_RGB(236, 240, 246),
        MW_COLOR_RGB(214, 222, 234),
        MW_COLOR_RGB(24, 30, 40),
        MW_COLOR_RGB(246, 248, 252),
        MW_COLOR_RGB(168, 180, 198),
        MW_COLOR_RGB(218, 226, 236),
        MW_COLOR_RGB(196, 208, 226),
        MW_COLOR_RGB(244, 247, 252),
        MW_COLOR_RGB(24, 30, 40),
        MW_COLOR_RGB(242, 244, 248),
        MW_COLOR_RGB(24, 30, 40),
        MW_COLOR_RGB(224, 229, 236),
        MW_COLOR_RGB(172, 182, 196),
        MW_COLOR_RGB(92, 106, 126),
        MW_COLOR_RGB(46, 132, 214),
        MW_COLOR_RGB(255, 255, 255)
    },
    {
        "High Contrast",
        MW_COLOR_RGB(0, 0, 0),
        MW_COLOR_RGB(10, 14, 24),
        MW_COLOR_RGB(255, 210, 0),
        MW_COLOR_RGB(0, 230, 150),
        MW_COLOR_RGB(0, 0, 0),
        MW_COLOR_RGB(24, 28, 36),
        MW_COLOR_RGB(255, 255, 255),
        MW_COLOR_RGB(12, 12, 16),
        MW_COLOR_RGB(255, 210, 0),
        MW_COLOR_RGB(28, 32, 40),
        MW_COLOR_RGB(56, 64, 78),
        MW_COLOR_RGB(10, 10, 14),
        MW_COLOR_RGB(255, 255, 255),
        MW_COLOR_RGB(12, 12, 16),
        MW_COLOR_RGB(255, 255, 255),
        MW_COLOR_RGB(24, 26, 32),
        MW_COLOR_RGB(255, 255, 255),
        MW_COLOR_RGB(198, 206, 218),
        MW_COLOR_RGB(0, 120, 215),
        MW_COLOR_RGB(255, 255, 255)
    },
    {
        "ReUnix Classic",
        MW_COLOR_RGB(18, 34, 42),
        MW_COLOR_RGB(30, 56, 68),
        MW_COLOR_RGB(214, 152, 62),
        MW_COLOR_RGB(88, 182, 132),
        MW_COLOR_RGB(32, 38, 42),
        MW_COLOR_RGB(48, 56, 62),
        MW_COLOR_RGB(234, 236, 232),
        MW_COLOR_RGB(36, 44, 48),
        MW_COLOR_RGB(88, 102, 110),
        MW_COLOR_RGB(54, 64, 70),
        MW_COLOR_RGB(74, 88, 96),
        MW_COLOR_RGB(38, 46, 50),
        MW_COLOR_RGB(234, 236, 232),
        MW_COLOR_RGB(228, 230, 224),
        MW_COLOR_RGB(28, 32, 36),
        MW_COLOR_RGB(208, 212, 204),
        MW_COLOR_RGB(132, 140, 136),
        MW_COLOR_RGB(98, 112, 116),
        MW_COLOR_RGB(184, 124, 44),
        MW_COLOR_RGB(255, 255, 255)
    }
};

static const char *const wallpaper_names[WALLPAPER_COUNT] = {
    "Nexus Wave",
    "Aurora Peaks",
    "Flow Grid",
    "Sunset Horizon",
    "ReUnix Emblem"
};

static const char *const scale_names[MW_SCALE_COUNT] = {
    "Fill",
    "Fit",
    "Stretch",
    "Center"
};

static int active_theme;
static int active_wallpaper;
static int active_scale = MW_SCALE_FILL;

int mw_theme_count(void) { return THEME_COUNT; }
int mw_theme_index(void) { return active_theme; }

void mw_theme_set(int index)
{
    if (index >= 0 && index < THEME_COUNT)
        active_theme = index;
}

void mw_theme_next(void)
{
    active_theme = (active_theme + 1) % THEME_COUNT;
}

const char *mw_theme_name(void)
{
    return themes[active_theme].name;
}

const char *mw_theme_name_at(int index)
{
    if (index < 0 || index >= THEME_COUNT)
        return "Unknown";
    return themes[index].name;
}

const mw_theme_palette *mw_theme_current(void)
{
    return &themes[active_theme];
}

int mw_wallpaper_count(void) { return WALLPAPER_COUNT; }
int mw_wallpaper_index(void) { return active_wallpaper; }

void mw_wallpaper_set(int index)
{
    if (index >= 0 && index < WALLPAPER_COUNT)
        active_wallpaper = index;
}

void mw_wallpaper_next(void)
{
    active_wallpaper = (active_wallpaper + 1) % WALLPAPER_COUNT;
}

const char *mw_wallpaper_name(void)
{
    return wallpaper_names[active_wallpaper];
}

const char *mw_wallpaper_name_at(int index)
{
    if (index < 0 || index >= WALLPAPER_COUNT)
        return "Unknown";
    return wallpaper_names[index];
}

int mw_scale_count(void) { return MW_SCALE_COUNT; }
int mw_scale_index(void) { return active_scale; }

void mw_scale_set(int mode)
{
    if (mode >= 0 && mode < MW_SCALE_COUNT)
        active_scale = mode;
}

void mw_scale_next(void)
{
    active_scale = (active_scale + 1) % MW_SCALE_COUNT;
}

const char *mw_scale_name(void)
{
    return scale_names[active_scale];
}

const char *mw_scale_name_at(int mode)
{
    if (mode < 0 || mode >= MW_SCALE_COUNT)
        return "Fill";
    return scale_names[mode];
}

void mw_wallpaper_compute_rect(int img_w, int img_h, int dst_w, int dst_h,
                             int mode, int *ox, int *oy, int *ow, int *oh)
{
    int x = 0;
    int y = 0;
    int w = dst_w;
    int h = dst_h;

    if (img_w > 0 && img_h > 0 && dst_w > 0 && dst_h > 0) {
        if (mode == MW_SCALE_CENTER) {
            w = img_w;
            h = img_h;
            x = (dst_w - w) / 2;
            y = (dst_h - h) / 2;
        } else if (mode == MW_SCALE_FIT) {
            if (img_w * dst_h > dst_w * img_h) {
                w = dst_w;
                h = (img_h * dst_w) / img_w;
            } else {
                h = dst_h;
                w = (img_w * dst_h) / img_h;
            }
            x = (dst_w - w) / 2;
            y = (dst_h - h) / 2;
        } else if (mode == MW_SCALE_FILL) {
            if (img_w * dst_h < dst_w * img_h) {
                w = dst_w;
                h = (img_h * dst_w) / img_w;
            } else {
                h = dst_h;
                w = (img_w * dst_h) / img_h;
            }
            x = (dst_w - w) / 2;
            y = (dst_h - h) / 2;
        }
    }
    if (ox != NULL) *ox = x;
    if (oy != NULL) *oy = y;
    if (ow != NULL) *ow = w;
    if (oh != NULL) *oh = h;
}
