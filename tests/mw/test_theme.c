/* ReUnix project code; not part of original Research Unix V7. */

#include <stdio.h>
#include <string.h>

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
    int i;
    int ox, oy, ow, oh;

    check("12 themes", mw_theme_count() == 12);
    check("5 wallpapers", mw_wallpaper_count() == 5);
    check("4 scale modes", mw_scale_count() == 4);
    check("default Breeze Dark", strcmp(mw_theme_name(), "Breeze Dark") == 0);
    check("default Nexus Wave", strcmp(mw_wallpaper_name(), "Nexus Wave") == 0);
    check("default Fill", strcmp(mw_scale_name(), "Fill") == 0);

    for (i = 0; i < mw_theme_count(); i++) {
        mw_theme_next();
        check("theme palette non-null", mw_theme_current() != NULL);
    }
    check("theme wrapped back to 0", mw_theme_index() == 0);

    mw_theme_set(1);
    check("Breeze Light", strcmp(mw_theme_name(), "Breeze Light") == 0);
    mw_theme_set(5);
    check("Dracula", strcmp(mw_theme_name(), "Dracula") == 0);
    mw_theme_set(10);
    check("High Contrast", strcmp(mw_theme_name(), "High Contrast") == 0);
    mw_theme_set(11);
    check("ReUnix Classic", strcmp(mw_theme_name(), "ReUnix Classic") == 0);
    mw_theme_set(0);

    for (i = 0; i < mw_wallpaper_count(); i++) {
        mw_wallpaper_next();
        check("wallpaper name non-null", mw_wallpaper_name() != NULL);
    }
    check("wallpaper wrapped back to 0", mw_wallpaper_index() == 0);

    mw_wallpaper_compute_rect(800, 600, 1280, 682, MW_SCALE_STRETCH, &ox, &oy, &ow, &oh);
    check("stretch rect", ox == 0 && oy == 0 && ow == 1280 && oh == 682);
    mw_wallpaper_compute_rect(800, 600, 1280, 682, MW_SCALE_CENTER, &ox, &oy, &ow, &oh);
    check("center rect", ox == 240 && oy == 41 && ow == 800 && oh == 600);
    mw_wallpaper_compute_rect(800, 600, 1280, 682, MW_SCALE_FIT, &ox, &oy, &ow, &oh);
    check("fit rect height", oh == 682 && ow < 1280 && ox > 0);
    mw_wallpaper_compute_rect(800, 600, 1280, 682, MW_SCALE_FILL, &ox, &oy, &ow, &oh);
    check("fill rect width", ow == 1280 && oh >= 682);

    return failures == 0 ? 0 : 1;
}
