/* ReUnix project code; not part of original Research Unix V7. */

#ifndef MW_THEME_H
#define MW_THEME_H

#include <stdint.h>

#define MW_COLOR_RGB(r, g, b) \
    ((uint32_t)(r) | ((uint32_t)(g) << 8) | ((uint32_t)(b) << 16))

enum {
    MW_SCALE_FILL = 0,
    MW_SCALE_FIT = 1,
    MW_SCALE_STRETCH = 2,
    MW_SCALE_CENTER = 3,
    MW_SCALE_COUNT = 4
};

typedef struct mw_theme_palette {
    const char *name;
    uint32_t desktop_top;
    uint32_t desktop_bottom;
    uint32_t accent;
    uint32_t accent2;
    uint32_t panel;
    uint32_t panel_hi;
    uint32_t panel_text;
    uint32_t card;
    uint32_t card_border;
    uint32_t button;
    uint32_t button_hi;
    uint32_t menu;
    uint32_t menu_text;
    uint32_t window_bg;
    uint32_t window_text;
    uint32_t toolbar_bg;
    uint32_t border;
    uint32_t muted;
    uint32_t select;
    uint32_t select_text;
} mw_theme_palette;

int mw_theme_count(void);
int mw_theme_index(void);
void mw_theme_set(int index);
void mw_theme_next(void);
const char *mw_theme_name(void);
const char *mw_theme_name_at(int index);
const mw_theme_palette *mw_theme_current(void);

int mw_wallpaper_count(void);
int mw_wallpaper_index(void);
void mw_wallpaper_set(int index);
void mw_wallpaper_next(void);
const char *mw_wallpaper_name(void);
const char *mw_wallpaper_name_at(int index);

int mw_scale_count(void);
int mw_scale_index(void);
void mw_scale_set(int mode);
void mw_scale_next(void);
const char *mw_scale_name(void);
const char *mw_scale_name_at(int mode);
void mw_wallpaper_compute_rect(int img_w, int img_h, int dst_w, int dst_h,
                             int mode, int *ox, int *oy, int *ow, int *oh);

#endif
