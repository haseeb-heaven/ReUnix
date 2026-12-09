/* ReUnix project code; not part of original Research Unix V7.
 *
 * Persistent UDE appearance configuration (/etc/ude.conf) using pure-C11
 * key=value parsing and V7 filesystem helpers.
 */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mw/mw_config.h"
#ifdef REUNIX
#include "mw/mw_fs.h"
#endif
#include "mw/mw_theme.h"

static void trim_line(char *s)
{
    size_t len = strlen(s);

    while (len > 0 && (s[len - 1] == '\r' || s[len - 1] == '\n' ||
                       s[len - 1] == ' ' || s[len - 1] == '\t')) {
        s[--len] = '\0';
    }
}

void mw_config_defaults(mw_ude_config *out)
{
    if (out == NULL)
        return;
    out->theme_index = 0;
    out->wallpaper_index = 0;
    out->scale_mode = MW_SCALE_FILL;
    out->wallpaper_path[0] = '\0';
    out->panel_pos = 0;
    out->workspace_count = 4;
    out->double_click_ms = 500;
    out->snap_enabled = 1;
}

void mw_config_parse(const char *text, mw_ude_config *out)
{
    char line[192];
    const char *p;

    if (out == NULL)
        return;
    mw_config_defaults(out);
    if (text == NULL)
        return;

    p = text;
    while (*p != '\0') {
        size_t n = 0;
        char *eq;

        while (*p != '\0' && *p != '\n' && n + 1 < sizeof(line))
            line[n++] = *p++;
        while (*p != '\0' && *p != '\n')
            p++;
        if (*p == '\n')
            p++;
        line[n] = '\0';
        trim_line(line);

        if (line[0] == '\0' || line[0] == '#')
            continue;
        eq = strchr(line, '=');
        if (eq == NULL)
            continue;
        *eq = '\0';
        {
            const char *key = line;
            const char *val = eq + 1;
            int i;

            if (strcmp(key, "theme") == 0) {
                for (i = 0; i < mw_theme_count(); i++) {
                    if (strcmp(val, mw_theme_name_at(i)) == 0) {
                        out->theme_index = i;
                        break;
                    }
                }
            } else if (strcmp(key, "wallpaper") == 0) {
                for (i = 0; i < mw_wallpaper_count(); i++) {
                    if (strcmp(val, mw_wallpaper_name_at(i)) == 0) {
                        out->wallpaper_index = i;
                        break;
                    }
                }
            } else if (strcmp(key, "scale") == 0) {
                for (i = 0; i < mw_scale_count(); i++) {
                    if (strcmp(val, mw_scale_name_at(i)) == 0) {
                        out->scale_mode = i;
                        break;
                    }
                }
            } else if (strcmp(key, "wallpaper_path") == 0) {
                (void)snprintf(out->wallpaper_path, sizeof(out->wallpaper_path), "%s", val);
            } else if (strcmp(key, "panel_pos") == 0) {
                if (strcmp(val, "top") == 0 || strcmp(val, "1") == 0)
                    out->panel_pos = 1;
                else if (strcmp(val, "bottom") == 0 || strcmp(val, "0") == 0)
                    out->panel_pos = 0;
            } else if (strcmp(key, "workspaces") == 0) {
                int ws = atoi(val);
                if (ws >= 1 && ws <= 4)
                    out->workspace_count = ws;
            } else if (strcmp(key, "double_click_ms") == 0) {
                int ms = atoi(val);
                if (ms == 300 || ms == 500 || ms == 700)
                    out->double_click_ms = ms;
            } else if (strcmp(key, "snap_enabled") == 0) {
                if (strcmp(val, "0") == 0 || strcmp(val, "false") == 0)
                    out->snap_enabled = 0;
                else if (strcmp(val, "1") == 0 || strcmp(val, "true") == 0)
                    out->snap_enabled = 1;
            }
        }
    }
}

int mw_config_serialize(const mw_ude_config *cfg, char *buf, int cap)
{
    if (cfg == NULL || buf == NULL || cap <= 0)
        return -1;
    return snprintf(buf, (size_t)cap,
                    "# ReUnix UDE appearance & workspace configuration\n"
                    "theme=%s\n"
                    "wallpaper=%s\n"
                    "scale=%s\n"
                    "wallpaper_path=%s\n"
                    "panel_pos=%s\n"
                    "workspaces=%d\n"
                    "double_click_ms=%d\n"
                    "snap_enabled=%d\n",
                    mw_theme_name_at(cfg->theme_index),
                    mw_wallpaper_name_at(cfg->wallpaper_index),
                    mw_scale_name_at(cfg->scale_mode),
                    cfg->wallpaper_path,
                    cfg->panel_pos == 1 ? "top" : "bottom",
                    cfg->workspace_count,
                    cfg->double_click_ms,
                    cfg->snap_enabled ? 1 : 0);
}

#ifdef REUNIX
bool mw_config_load_file(const char *path, mw_ude_config *out)
{
    char buf[512];
    int len;

    if (out == NULL)
        return false;
    mw_config_defaults(out);
    if (path == NULL)
        return false;
    len = mw_fs_readfile(path, buf, (int)sizeof(buf));
    if (len < 0)
        return false;
    mw_config_parse(buf, out);
    return true;
}

bool mw_config_save_file(const char *path, const mw_ude_config *cfg)
{
    char buf[512];
    int len;

    if (path == NULL || cfg == NULL)
        return false;
    len = mw_config_serialize(cfg, buf, (int)sizeof(buf));
    if (len <= 0 || len >= (int)sizeof(buf))
        return false;
    return mw_fs_writefile(path, buf, len) >= 0;
}
#endif

static char active_config_path[128] = MW_CONFIG_PATH;

void mw_config_set_active_path(const char *path)
{
    if (path != NULL && path[0] != '\0')
        snprintf(active_config_path, sizeof(active_config_path), "%s", path);
    else
        snprintf(active_config_path, sizeof(active_config_path), "%s", MW_CONFIG_PATH);
}

const char *mw_config_active_path(void)
{
    return active_config_path;
}

void mw_config_apply(const mw_ude_config *cfg)
{
    if (cfg == NULL)
        return;
    mw_theme_set(cfg->theme_index);
    mw_wallpaper_set(cfg->wallpaper_index);
    mw_scale_set(cfg->scale_mode);
}

void mw_config_capture(mw_ude_config *cfg)
{
    if (cfg == NULL)
        return;
    cfg->theme_index = mw_theme_index();
    cfg->wallpaper_index = mw_wallpaper_index();
    cfg->scale_mode = mw_scale_index();
}
