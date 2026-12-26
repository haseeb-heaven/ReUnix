/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include <stdio.h>
#include <string.h>

#include "ude/UAppsExtra.h"
#include "ude/ude_catalog.h"
#include "ude/ude_fileman.h"
#include "ude/ude_cursor.h"
#include "ude/ude_desktop.h"
#include "ude/ude_kde.h"
#include "ude/ude_menu.h"
#include "ude/ude_platform.h"

#include "test_harness.h"

static void w6_click(ude_desktop *desktop, int x, int y)
{
    ude_event down = ude_event_make_mouse(UDE_EVENT_MOUSE_DOWN, x, y, UDE_MOUSE_BUTTON_LEFT);
    ude_event up = ude_event_make_mouse(UDE_EVENT_MOUSE_UP, x, y, UDE_MOUSE_BUTTON_LEFT);

    ude_desktop_handle_event(desktop, &down);
    ude_desktop_handle_event(desktop, &up);
}

static void test_w6_cursor(void)
{
    int hot_x = -1;
    int hot_y = -1;

    ude_cursor_hotspot(UDE_CURSOR_ARROW, &hot_x, &hot_y);
    UDE_CHECK_EQUAL_INT(0, hot_x);
    UDE_CHECK_EQUAL_INT(0, hot_y);

    ude_cursor_hotspot(UDE_CURSOR_HAND, &hot_x, &hot_y);
    UDE_CHECK(hot_x > 0);
    UDE_CHECK_EQUAL_INT(0, hot_y);

    ude_cursor_hotspot(UDE_CURSOR_TEXT, &hot_x, &hot_y);
    UDE_CHECK(hot_x > 0 && hot_y > 0);

    ude_cursor_hotspot(UDE_CURSOR_MOVE, &hot_x, &hot_y);
    UDE_CHECK_EQUAL_INT(6, hot_x);
    UDE_CHECK_EQUAL_INT(7, hot_y);

    for (int shape = 0; shape < UDE_CURSOR_SHAPE_COUNT; shape++) {
        const char *const *rows = ude_cursor_bitmap((ude_cursor_shape)shape);
        UDE_CHECK(rows != NULL);
        for (int row = 0; row < UDE_CURSOR_HEIGHT; row++) {
            UDE_CHECK_EQUAL_INT(UDE_CURSOR_WIDTH, (int)strlen(rows[row]));
        }
        UDE_CHECK(ude_cursor_shape_name((ude_cursor_shape)shape)[0] != '\0');
    }
}

static void test_w6_menu_editor(void)
{
    ude_kde_launcher_entry entries[UDE_KDE_LAUNCHER_MAX_ITEMS];
    int all_count;
    int filtered_count;
    int catalog_count = ude_catalog_count();

    UDE_CHECK(catalog_count >= 23);
    for (int index = 0; index < catalog_count; index++) {
        const ude_app_catalog_entry *entry = &ude_catalog_entries()[index];
        const char *origin = ude_catalog_origin(entry->action);
        UDE_CHECK(strcmp(origin, "ORIGINAL") == 0 || strcmp(origin, "MODERN") == 0 ||
                  strcmp(origin, "HYBRID") == 0);
    }

    ude_menu_set_file_path(UDE_TEST_OUTPUT_DIR "/w6-menu.conf");
    ude_menu_reset();
    all_count = ude_kde_launcher_build(1, "", entries, UDE_KDE_LAUNCHER_MAX_ITEMS);
    UDE_CHECK(all_count > 10);

    ude_menu_set_enabled(2, false);
    UDE_CHECK(ude_menu_save());
    ude_menu_set_file_path(UDE_TEST_OUTPUT_DIR "/w6-menu.conf");
    UDE_CHECK(!ude_menu_is_enabled(2));
    filtered_count = ude_kde_launcher_build(1, "", entries, UDE_KDE_LAUNCHER_MAX_ITEMS);
    UDE_CHECK_EQUAL_INT(all_count - 1, filtered_count);

    ude_menu_reset();
    UDE_CHECK(ude_menu_save());
    UDE_CHECK(ude_menu_is_enabled(2));
    (void)ude_menu_load();
}

static void test_w6_new_app_windows(void)
{
    static ude_framebuffer framebuffer;
    static ude_desktop desktop;
    ude_rect area;

    UDE_CHECK(ude_fb_create(&framebuffer, 1024, 768, UDE_PIXEL_FORMAT_RGB888));
    ude_desktop_init(&desktop, &framebuffer, ".");
    desktop.login_active = false;
    desktop.lock_active = false;

    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_OPEN_ARCHIVE));
    UDE_CHECK(ude_wm_window_by_title(&desktop.window_manager, "Unix - Archive") != NULL);
    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_OPEN_SCREENSHOT));
    UDE_CHECK(ude_wm_window_by_title(&desktop.window_manager, "Unix - Screenshot") != NULL);
    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_OPEN_DISKUSAGE));
    UDE_CHECK(ude_wm_window_by_title(&desktop.window_manager, "Unix - Disk Usage") != NULL);
    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_OPEN_PACKAGES));
    UDE_CHECK(ude_wm_window_by_title(&desktop.window_manager, "Unix - Packages") != NULL);
    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_OPEN_MENU_EDITOR));
    UDE_CHECK(ude_wm_window_by_title(&desktop.window_manager, "Unix - Menu Editor") != NULL);
    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_OPEN_CLOCK_APP));
    UDE_CHECK(ude_wm_window_by_title(&desktop.window_manager, "Unix - Clock") != NULL);
    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_OPEN_BROWSER));
    UDE_CHECK(ude_wm_window_by_title(&desktop.window_manager, "Unix - Browser") != NULL);

    ude_desktop_render(&desktop);
    UDE_CHECK(ude_fb_write_ppm(&framebuffer, UDE_TEST_OUTPUT_DIR "/w6_apps.ppm"));

    /* Menu editor toggles one entry through a real click. */
    {
        ude_window *editor = ude_wm_window_by_title(&desktop.window_manager, "Unix - Menu Editor");
        UDE_CHECK(editor != NULL);
        if (editor != NULL) {
            ude_wm_focus_window(&desktop.window_manager, editor);
            ude_wm_raise_window(&desktop.window_manager, editor);
            area = ude_wm_window_content_area(editor);
            w6_click(&desktop, area.x + 20, area.y + 36 + 3 * 19 + 9);
            UDE_CHECK(!ude_menu_is_enabled(ude_catalog_entries()[3].identifier));
            ude_menu_reset();
            (void)ude_menu_save();
        }
    }

    /* Screenshot path writes a real PPM of the framebuffer. */
    UDE_CHECK(ude_desktop_request_screenshot(&desktop));
    UDE_CHECK(ude_desktop_process_screenshot(&desktop));
    {
        ude_path_information info;
        char error[UDE_ERROR_CAPACITY];

        UDE_CHECK(ude_platform_get_path_information("/tmp/ude-shot-1.ppm", &info, error,
                                                    sizeof(error)));
        UDE_CHECK(info.size > (uint32_t)(256 * 192 * 3));
        UDE_CHECK(strstr(ude_desktop_screenshot_status(&desktop), "/tmp/ude-shot-1.ppm") != NULL);
    }

    ude_apps_extra_reset();
}

static void test_w6_settings_pages(void)
{
    static ude_framebuffer framebuffer;
    static ude_desktop desktop;
    ude_window *settings;
    ude_rect content;
    int tab_width;
    int tab_gap = 4;

    UDE_CHECK(ude_fb_create(&framebuffer, 1024, 768, UDE_PIXEL_FORMAT_RGB888));
    ude_desktop_init(&desktop, &framebuffer, ".");
    desktop.login_active = false;
    desktop.lock_active = false;
    UDE_CHECK(ude_desktop_execute_action(&desktop, UDE_DESKTOP_ACTION_OPEN_SETTINGS));
    settings = ude_wm_window_by_title(&desktop.window_manager, "Unix - Settings");
    UDE_CHECK(settings != NULL);
    if (settings == NULL) {
        return;
    }
    content = ude_wm_window_content_area(settings);
    tab_width = (content.width - 24 - tab_gap * 7) / 8;

    /* Display tab: cycle workspace count. */
    w6_click(&desktop, content.x + 12 + 2 * (tab_width + tab_gap) + tab_width / 2,
             content.y + 20);
    UDE_CHECK_EQUAL_INT(2, desktop.settings_page);
    {
        int before = desktop.window_manager.workspace_count;
        w6_click(&desktop, content.x + 16 + 40, content.y + 40 + 13);
        UDE_CHECK_EQUAL_INT(before == 2 ? 4 : (before == 4 ? 6 : 2),
                            desktop.window_manager.workspace_count);
    }

    /* Accessibility tab: toggle night light and high contrast. */
    w6_click(&desktop, content.x + 12 + 3 * (tab_width + tab_gap) + tab_width / 2,
             content.y + 20);
    UDE_CHECK_EQUAL_INT(3, desktop.settings_page);
    {
        bool before = desktop.night_light;
        w6_click(&desktop, content.x + 16 + 40, content.y + 40 + 2 * 30 + 13);
        UDE_CHECK(desktop.night_light != before);
        w6_click(&desktop, content.x + 16 + 40, content.y + 40 + 13);
        UDE_CHECK(desktop.theme == ude_theme_by_name("High Contrast"));
    }
    ude_desktop_render(&desktop);
    UDE_CHECK(ude_fb_write_ppm(&framebuffer, UDE_TEST_OUTPUT_DIR "/w6_settings.ppm"));
}

static void test_w6_fileman_search_perms(void)
{
    ude_file_manager manager;
    ude_path_information info;
    char error[UDE_ERROR_CAPACITY] = {0};
    char dir[UDE_PATH_CAPACITY];
    char alpha[UDE_PATH_CAPACITY];
    char beta[UDE_PATH_CAPACITY];
    char path[UDE_PATH_CAPACITY];

    UDE_CHECK(ude_platform_join_path(dir, sizeof(dir), UDE_TEST_OUTPUT_DIR, "w6fm"));
    UDE_CHECK(ude_platform_create_directory(dir, error, sizeof(error)));
    UDE_CHECK(ude_platform_join_path(alpha, sizeof(alpha), dir, "alpha.txt"));
    UDE_CHECK(ude_platform_join_path(beta, sizeof(beta), dir, "beta.txt"));
    UDE_CHECK(ude_platform_write_file(alpha, "a", 1, error, sizeof(error)));
    UDE_CHECK(ude_platform_write_file(beta, "b", 1, error, sizeof(error)));

    UDE_CHECK(ude_fileman_initialize(&manager, dir));
    UDE_CHECK_EQUAL_INT(2, manager.entry_count);
    UDE_CHECK(ude_fileman_set_filter(&manager, "ALP"));
    UDE_CHECK_EQUAL_INT(1, manager.entry_count);
    UDE_CHECK(strcmp(manager.entries[0].name, "alpha.txt") == 0);
    UDE_CHECK(ude_fileman_set_filter(&manager, "missing"));
    UDE_CHECK_EQUAL_INT(0, manager.entry_count);
    UDE_CHECK(ude_fileman_set_filter(&manager, ""));
    UDE_CHECK_EQUAL_INT(2, manager.entry_count);

    UDE_CHECK(ude_fileman_set_selection(&manager, 0));
    UDE_CHECK(ude_fileman_chmod_selected(&manager, 0600));
    UDE_CHECK(ude_platform_join_path(path, sizeof(path), dir, manager.entries[0].name));
    UDE_CHECK(ude_platform_get_path_information(path, &info, error, sizeof(error)));
    UDE_CHECK_EQUAL_INT(0600, (int)(info.mode & 0777U));

    (void)ude_platform_remove_file(alpha, error, sizeof(error));
    (void)ude_platform_remove_file(beta, error, sizeof(error));
    (void)ude_platform_remove_directory(dir, error, sizeof(error));
}

void ude_test_w6_apps(void)
{
    test_w6_cursor();
    test_w6_menu_editor();
    test_w6_new_app_windows();
    test_w6_settings_pages();
    test_w6_fileman_search_perms();
}
