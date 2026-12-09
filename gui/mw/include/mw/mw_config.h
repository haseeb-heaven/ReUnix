/* ReUnix project code; not part of original Research Unix V7. */

#ifndef MW_CONFIG_H
#define MW_CONFIG_H

#include <stdbool.h>

#define MW_CONFIG_PATH "/etc/ude.conf"

typedef struct mw_ude_config {
    int theme_index;
    int wallpaper_index;
    int scale_mode;
    char wallpaper_path[128];
    int panel_pos;
    int workspace_count;
    int double_click_ms;
    int snap_enabled;
} mw_ude_config;

void mw_config_defaults(mw_ude_config *out);
void mw_config_parse(const char *text, mw_ude_config *out);
int mw_config_serialize(const mw_ude_config *cfg, char *buf, int cap);

bool mw_config_load_file(const char *path, mw_ude_config *out);
bool mw_config_save_file(const char *path, const mw_ude_config *cfg);
void mw_config_set_active_path(const char *path);
const char *mw_config_active_path(void);
void mw_config_apply(const mw_ude_config *cfg);
void mw_config_capture(mw_ude_config *cfg);

#endif
