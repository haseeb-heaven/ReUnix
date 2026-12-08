/* ReUnix project code; not part of original Research Unix V7. */

#include <string.h>

#include "test_harness.h"
#include "ude/ude_desktop.h"
#include "ude/ude_fb.h"
#include "ude/ude_icons.h"
#include "ude/ude_monitor.h"
#include "ude/ude_nuklear.h"
#include "ude/ude_settings.h"
#include "ude/ude_widgets.h"

void ude_test_customization(void)
{
    static ude_framebuffer fb;
    static ude_desktop desktop;
    ude_color px0;
    ude_color px1;
    const ude_icon_theme *icon_theme;
    ude_widget_registry widgets;
    ude_settings settings;
    ude_display_layout layout;
    const ude_monitor *primary;

    /* #36: Wallpaper selection */
    UDE_CHECK(strcmp(ude_desktop_wallpaper_name(0), "Theme Default") == 0);
    UDE_CHECK(strcmp(ude_desktop_wallpaper_name(1), "Slate Horizon") == 0);
    UDE_CHECK(strcmp(ude_desktop_wallpaper_name(2), "Ocean Dusk") == 0);
    UDE_CHECK(strcmp(ude_desktop_wallpaper_name(3), "Amber Dawn") == 0);

    UDE_CHECK(ude_fb_create(&fb, 640, 480, UDE_PIXEL_FORMAT_RGB888));
    ude_desktop_init(&desktop, &fb, "/tmp");
    ude_desktop_set_wallpaper(&desktop, 1);
    ude_desktop_render(&desktop);
    UDE_CHECK(ude_fb_get_pixel(&fb, 10, 40, &px0));

    ude_desktop_set_wallpaper(&desktop, 3);
    UDE_CHECK_EQUAL_INT(3, desktop.wallpaper_index);
    ude_desktop_render(&desktop);
    UDE_CHECK(ude_fb_get_pixel(&fb, 10, 40, &px1));
    UDE_CHECK(px0.red != px1.red || px0.green != px1.green || px0.blue != px1.blue);

    /* #37: Icon themes */
    UDE_CHECK(ude_icon_theme_count() >= 1);
    icon_theme = ude_icon_theme_at(0);
    UDE_CHECK(icon_theme != NULL);
    UDE_CHECK(ude_icon_theme_by_name(icon_theme->name) == icon_theme);
    (void)ude_icon_theme_color(icon_theme, (ude_color){0x38, 0xbd, 0xf8}, 1);

    /* #38: Panel and desktop widgets */
    ude_widgets_init(&widgets, 640);
    UDE_CHECK(widgets.count > 0);
    UDE_CHECK(ude_widgets_name(UDE_WIDGET_CLOCK) != NULL);
    {
        int before = ude_widgets_enabled_count(&widgets);
        UDE_CHECK(ude_widgets_toggle(&widgets, UDE_WIDGET_NOTES));
        UDE_CHECK(ude_widgets_enabled_count(&widgets) != before);
        UDE_CHECK(ude_widgets_set_enabled(&widgets, UDE_WIDGET_CLOCK, true));
        UDE_CHECK(ude_widgets_find(&widgets, UDE_WIDGET_CLOCK) != NULL);
    }

    /* #39: Persistent desktop configuration */
    ude_settings_init(&settings, "/tmp/reunix_test_settings.conf");
    UDE_CHECK(ude_settings_set(&settings, "theme", "dark"));
    UDE_CHECK(ude_settings_set_bool(&settings, "night_light", true));
    UDE_CHECK(ude_settings_set_int(&settings, "wallpaper", 2));
    UDE_CHECK(ude_settings_save(&settings));
    ude_settings_reset(&settings);
    UDE_CHECK_EQUAL_INT(0, settings.count);
    UDE_CHECK(ude_settings_load(&settings));
    UDE_CHECK(strcmp(ude_settings_get(&settings, "theme", "light"), "dark") == 0);
    UDE_CHECK(ude_settings_get_bool(&settings, "night_light", false));
    UDE_CHECK_EQUAL_INT(2, ude_settings_get_int(&settings, "wallpaper", 0));

    /* #40: Display configuration and resolution management */
    ude_monitors_init(&layout, 1280, 720);
    primary = ude_monitors_primary(&layout);
    UDE_CHECK(primary != NULL);
    UDE_CHECK_EQUAL_INT(1280, primary->width);
    UDE_CHECK(ude_monitor_mode_supported(1024, 768, 60));
    {
        int second = ude_monitors_add(&layout, "HDMI-1", 1280, 0, 1024, 768, 60);
        UDE_CHECK(second >= 0);
        UDE_CHECK(ude_monitors_arrange_horizontal(&layout));
        UDE_CHECK(ude_monitors_set_resolution(&layout.monitors[second], 1280, 720, 60));
        UDE_CHECK(ude_monitors_set_rotation(&layout.monitors[second], 90));
        UDE_CHECK_EQUAL_INT(second, ude_monitors_at(&layout, 1300, 100));
    }

    /* #41 & #42: Font, text scaling, pointer speed, and accessibility */
    desktop.text_scale = 2;
    desktop.pointer_speed = 3;
    desktop.high_contrast = true;
    desktop.reduce_motion = true;
    desktop.night_light = true;
    ude_desktop_render(&desktop);
    UDE_CHECK(desktop.high_contrast && desktop.reduce_motion && desktop.night_light);

#if defined(UDE_NUKLEAR_AVAILABLE)
    ude_nuklear_shutdown(&desktop.nk);
#endif
    ude_fb_destroy(&fb);
}
