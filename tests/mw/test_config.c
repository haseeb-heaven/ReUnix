/* ReUnix project code; not part of original Research Unix V7. */

#include <stdio.h>
#include <string.h>

#include "mw/mw_config.h"
#include "mw/mw_theme.h"

static int failures;

static void check(const char *label, int cond)
{
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", label);
        failures++;
    }
}

int main(void)
{
    mw_ude_config cfg;
    mw_ude_config parsed;
    char buf[512];

    mw_config_defaults(&cfg);
    check("defaults", cfg.theme_index == 0 && cfg.wallpaper_index == 0 &&
                      cfg.scale_mode == MW_SCALE_FILL &&
                      cfg.panel_pos == 0 && cfg.workspace_count == 4 &&
                      cfg.double_click_ms == 500 && cfg.snap_enabled == 1);

    cfg.theme_index = 2;
    cfg.wallpaper_index = 4;
    cfg.scale_mode = MW_SCALE_FIT;
    cfg.panel_pos = 1;
    cfg.workspace_count = 3;
    cfg.double_click_ms = 300;
    cfg.snap_enabled = 0;
    snprintf(cfg.wallpaper_path, sizeof(cfg.wallpaper_path), "/etc/wall.bmp");
    check("serialize ok", mw_config_serialize(&cfg, buf, sizeof(buf)) > 0);

    mw_config_parse(buf, &parsed);
    check("roundtrip theme", parsed.theme_index == 2);
    check("roundtrip wallpaper", parsed.wallpaper_index == 4);
    check("roundtrip scale", parsed.scale_mode == MW_SCALE_FIT);
    check("roundtrip panel_pos", parsed.panel_pos == 1);
    check("roundtrip workspaces", parsed.workspace_count == 3);
    check("roundtrip dblclick", parsed.double_click_ms == 300);
    check("roundtrip snap", parsed.snap_enabled == 0);
    check("roundtrip path", strcmp(parsed.wallpaper_path, "/etc/wall.bmp") == 0);

    mw_config_parse("garbage line\ntheme=NoSuchTheme\nwallpaper=Bogus\nscale=Bad\n"
                    "panel_pos=left\nworkspaces=99\ndouble_click_ms=12\nsnap_enabled=maybe\n",
                    &parsed);
    check("malformed falls back to defaults",
          parsed.theme_index == 0 && parsed.wallpaper_index == 0 &&
          parsed.scale_mode == MW_SCALE_FILL && parsed.panel_pos == 0 &&
          parsed.workspace_count == 4 && parsed.double_click_ms == 500 &&
          parsed.snap_enabled == 1);

    mw_config_parse(NULL, &parsed);
    check("NULL input falls back to defaults", parsed.theme_index == 0);

    mw_config_apply(&cfg);
    check("apply updates theme", mw_theme_index() == 2 && mw_wallpaper_index() == 4);
    mw_theme_set(0);
    mw_wallpaper_set(0);
    mw_scale_set(0);

    return failures == 0 ? 0 : 1;
}
