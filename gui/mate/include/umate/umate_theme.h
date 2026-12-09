/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#ifndef UMATE_THEME_H
#define UMATE_THEME_H

#include <stdbool.h>
#include <stdint.h>

#define UMATE_RGB(r, g, b) \
    (0xFF000000U | ((uint32_t)(r) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(b))

#define UMATE_THEME_COUNT 8
#define UMATE_WALL_COUNT 4

typedef struct umate_theme {
    const char *name;
    uint32_t desktop_top;
    uint32_t desktop_bot;
    uint32_t panel;
    uint32_t panel_hi;
    uint32_t panel_text;
    uint32_t accent;
    uint32_t title_active;
    uint32_t title_inactive;
    uint32_t title_text;
    uint32_t window_bg;
    uint32_t window_text;
    uint32_t card;
    uint32_t border;
    uint32_t button;
    uint32_t select;
    uint32_t select_text;
    uint32_t muted;
} umate_theme;

typedef struct umate_config {
    int theme_index;
    int wall_index;
    int workspaces;
} umate_config;

int umate_theme_count(void);
int umate_theme_index(void);
void umate_theme_set(int index);
const char *umate_theme_name_at(int index);
const umate_theme *umate_theme_current(void);

int umate_wall_count(void);
int umate_wall_index(void);
void umate_wall_set(int index);
const char *umate_wall_name_at(int index);

void umate_config_defaults(umate_config *cfg);
void umate_config_parse(const char *text, umate_config *cfg);
int umate_config_serialize(const umate_config *cfg, char *buf, int cap);

#endif
