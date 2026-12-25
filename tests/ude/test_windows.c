/* ReUnix project code; not part of original Research Unix V7. */

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "ude/ude_compositor.h"
#include "ude/UFiles.h"
#include "ude/UTerminal.h"
#include "ude/ude_theme.h"
#include "ude/ude_wm.h"
#include "ude/vi_mode.h"

#include "test_harness.h"

static void create_test_directory(const char *path)
{
    mkdir(path, 0777);
}

static void remove_test_directory(const char *path)
{
    rmdir(path);
}

static void press_character(ude_window *window, char character)
{
    ude_event event = ude_event_make_key(UDE_EVENT_KEY_DOWN, (int)(unsigned char)character,
                                         character, 0);

    window->handle_event(window, &event, window->application_context);
}

static void press_keycode(ude_window *window, int keycode)
{
    ude_event event = ude_event_make_key(UDE_EVENT_KEY_DOWN, keycode, '\0', 0);

    window->handle_event(window, &event, window->application_context);
}

static void press_mouse(ude_window *window, int x, int y)
{
    ude_event event = ude_event_make_mouse(UDE_EVENT_MOUSE_DOWN, x, y, UDE_MOUSE_BUTTON_LEFT);

    window->handle_event(window, &event, window->application_context);
}

static void test_terminal_window_lifecycle(void)
{
    ude_window_manager manager;
    ude_window *window;

    ude_terminal_window_reset();
    ude_wm_init(&manager, ude_rect_make(0, 0, 800, 600), ude_theme_dark());

    UDE_CHECK(ude_terminal_window_open(&manager, UDE_TEST_OUTPUT_DIR));
    UDE_CHECK_EQUAL_INT(1, ude_terminal_window_count());
    UDE_CHECK_EQUAL_INT(1, ude_wm_visible_window_count(&manager));

    window = ude_wm_active_window(&manager);
    UDE_CHECK(window != NULL);
    UDE_CHECK_EQUAL_INT(UDE_WINDOW_KIND_TERMINAL, window->kind);
    UDE_CHECK(window->draw != NULL);
    UDE_CHECK(window->handle_event != NULL);

    for (const char *cursor = "echo window-shell-ok-31"; *cursor != '\0'; cursor++)
        press_character(window, *cursor);
    press_keycode(window, UDE_KEY_ENTER);

    int received_bytes = 0;
    for (int attempt = 0; attempt < 400 && received_bytes == 0; attempt++) {
        received_bytes = ude_terminal_window_pump_all();
        if (received_bytes == 0)
            ude_platform_sleep_milliseconds(10);
    }
    UDE_CHECK(received_bytes > 0);

    UDE_CHECK(ude_wm_close_window(&manager, window));
    UDE_CHECK_EQUAL_INT(0, ude_terminal_window_count());
    UDE_CHECK_EQUAL_INT(0, ude_wm_visible_window_count(&manager));

    ude_terminal_window_reset();
}

static void test_terminal_window_capacity(void)
{
    ude_window_manager manager;

    ude_terminal_window_reset();
    ude_wm_init(&manager, ude_rect_make(0, 0, 800, 600), ude_theme_dark());

    for (int index = 0; index < UDE_TERMINAL_WINDOW_CAPACITY; index++)
        UDE_CHECK(ude_terminal_window_open(&manager, UDE_TEST_OUTPUT_DIR));

    UDE_CHECK_EQUAL_INT(UDE_TERMINAL_WINDOW_CAPACITY, ude_terminal_window_count());
    UDE_CHECK(!ude_terminal_window_open(&manager, UDE_TEST_OUTPUT_DIR));

    ude_terminal_window_reset();
    UDE_CHECK_EQUAL_INT(0, ude_terminal_window_count());
}

static void test_terminal_window_draws(void)
{
    ude_window_manager manager;
    ude_compositor compositor;
    ude_framebuffer framebuffer;
    ude_window *window;

    ude_terminal_window_reset();
    ude_wm_init(&manager, ude_rect_make(0, 0, 640, 480), ude_theme_dark());
    UDE_CHECK(ude_fb_create(&framebuffer, 640, 480, UDE_PIXEL_FORMAT_RGB888));
    ude_compositor_init(&compositor, &framebuffer, &manager, ude_theme_dark());

    ude_fb_clear(&framebuffer, (ude_color){0, 0, 0});
    UDE_CHECK(ude_terminal_window_open(&manager, UDE_TEST_OUTPUT_DIR));
    window = ude_wm_active_window(&manager);
    UDE_CHECK(window != NULL);

    ude_compositor_invalidate_all(&compositor);
    ude_compositor_render(&compositor);
    UDE_CHECK(ude_fb_checksum(&framebuffer) != 0);

    ude_terminal_window_reset();
    ude_compositor_render(&compositor);
    ude_fb_destroy(&framebuffer);
}

static void test_file_manager_window_navigation(void)
{
    ude_window_manager manager;
    ude_window *window;
    ude_rect content_area;
    char base_path[UDE_PATH_CAPACITY];
    char directory_path[UDE_PATH_CAPACITY];
    char nested_path[UDE_PATH_CAPACITY];
    int content_x;

    snprintf(base_path, sizeof(base_path), "%s/ude-fileman-window", UDE_TEST_OUTPUT_DIR);
    snprintf(directory_path, sizeof(directory_path), "%.240s/browse", base_path);
    snprintf(nested_path, sizeof(nested_path), "%.240s/inside", directory_path);
    create_test_directory(base_path);
    create_test_directory(directory_path);
    create_test_directory(nested_path);

    ude_fileman_window_reset();
    ude_wm_init(&manager, ude_rect_make(0, 0, 800, 600), ude_theme_dark());
    UDE_CHECK(ude_fileman_window_open(&manager, directory_path, NULL, NULL));
    UDE_CHECK_EQUAL_INT(1, ude_fileman_window_count());
    UDE_CHECK(strcmp(ude_fileman_window_path(0), directory_path) == 0);

    window = ude_wm_active_window(&manager);
    UDE_CHECK(window != NULL);
    UDE_CHECK_EQUAL_INT(UDE_WINDOW_KIND_FILE_MANAGER, window->kind);

    content_area = ude_wm_window_content_area(window);
    content_x = content_area.x + 20;
    press_mouse(window, content_x, content_area.y + 52);
    press_mouse(window, content_x, content_area.y + 52);
    UDE_CHECK(strcmp(ude_fileman_window_path(0), nested_path) == 0);

    press_keycode(window, UDE_KEY_BACKSPACE);
    UDE_CHECK(strcmp(ude_fileman_window_path(0), directory_path) == 0);

    ude_fileman_window_reset();
    UDE_CHECK_EQUAL_INT(0, ude_fileman_window_count());

    remove_test_directory(nested_path);
    remove_test_directory(directory_path);
    remove_test_directory(base_path);
}

static void test_file_manager_window_create_directory(void)
{
    ude_window_manager manager;
    ude_window *window;
    char base_path[UDE_PATH_CAPACITY];
    char created_path[UDE_PATH_CAPACITY];
    struct stat information;

    snprintf(base_path, sizeof(base_path), "%s/ude-fileman-create", UDE_TEST_OUTPUT_DIR);
    create_test_directory(base_path);
    snprintf(created_path, sizeof(created_path), "%.230s/created-by-ude", base_path);
    remove_test_directory(created_path);

    ude_fileman_window_reset();
    ude_wm_init(&manager, ude_rect_make(0, 0, 800, 600), ude_theme_dark());
    UDE_CHECK(ude_fileman_window_open(&manager, base_path, NULL, NULL));

    window = ude_wm_active_window(&manager);
    UDE_CHECK(window != NULL);

    press_character(window, 'n');
    for (const char *cursor = "created-by-ude"; *cursor != '\0'; cursor++)
        press_character(window, *cursor);
    press_keycode(window, UDE_KEY_ENTER);

    UDE_CHECK(stat(created_path, &information) == 0);
    UDE_CHECK(S_ISDIR(information.st_mode));

    ude_fileman_window_reset();
    remove_test_directory(created_path);
    remove_test_directory(base_path);
}

static void test_vim_keybindings(void)
{
    static char data[256];
    size_t len = 0;
    size_t cursor = 0;
    bool modified = false;
    vi_buffer buf = {data, sizeof(data), &len, &cursor, &modified};
    vi_state st;
    char status[128];

    snprintf(data, sizeof(data), "  hello world\nfoo (bar)\nbaz");
    len = strlen(data);
    vi_init(&st, true);

    vi_render_status(&st, status, sizeof(status));
    UDE_CHECK(strstr(status, "VIM NORMAL") != NULL);

    /* ^ jumps to first non-blank ('h' at index 2), e jumps to 'o' (index 6) */
    UDE_CHECK(vi_test_handle_text(&st, &buf, "^", NULL, NULL));
    UDE_CHECK_EQUAL_INT(2, (long)cursor);
    UDE_CHECK(vi_test_handle_text(&st, &buf, "e", NULL, NULL));
    UDE_CHECK_EQUAL_INT(6, (long)cursor);

    /* G jumps to last line, gg jumps back to line 1 */
    UDE_CHECK(vi_test_handle_text(&st, &buf, "G", NULL, NULL));
    UDE_CHECK(cursor >= 24);
    UDE_CHECK(vi_test_handle_text(&st, &buf, "gg", NULL, NULL));
    UDE_CHECK_EQUAL_INT(0, (long)cursor);

    /* >> indents line 1 by 4 spaces, << dedents it back */
    UDE_CHECK(vi_test_handle_text(&st, &buf, ">>", NULL, NULL));
    UDE_CHECK(strncmp(data, "      hello", 11) == 0);
    UDE_CHECK(vi_test_handle_text(&st, &buf, "<<", NULL, NULL));
    UDE_CHECK(strncmp(data, "  hello", 7) == 0);

    /* ~ toggles case, r replaces char */
    UDE_CHECK(vi_test_handle_text(&st, &buf, "^~", NULL, NULL));
    UDE_CHECK(data[2] == 'H');
    cursor = 2;
    UDE_CHECK(vi_test_handle_text(&st, &buf, "rh", NULL, NULL));
    UDE_CHECK(data[2] == 'h');

    /* % jumps to matching parenthesis on line 2 */
    UDE_CHECK(vi_test_handle_text(&st, &buf, ":2\n", NULL, NULL));
    cursor = (size_t)(strchr(data, '(') - data);
    UDE_CHECK(vi_test_handle_text(&st, &buf, "%", NULL, NULL));
    UDE_CHECK(data[cursor] == ')');

    /* dw deletes word, u undoes, Ctrl+r redoes */
    cursor = 2;
    UDE_CHECK(vi_test_handle_text(&st, &buf, "dw", NULL, NULL));
    UDE_CHECK(strncmp(data + 2, "world", 5) == 0);
    UDE_CHECK(vi_test_handle_text(&st, &buf, "u", NULL, NULL));
    UDE_CHECK(strncmp(data + 2, "hello", 5) == 0);
    {
        ude_event redo_ev = ude_event_make_key(UDE_EVENT_KEY_DOWN, 'r', 'r',
                                               UDE_MODIFIER_CONTROL);
        UDE_CHECK(vi_handle_key(&st, &buf, &redo_ev, NULL, NULL));
        UDE_CHECK(strncmp(data + 2, "world", 5) == 0);
    }

    /* J joins line 1 and line 2 */
    UDE_CHECK(vi_test_handle_text(&st, &buf, "ggJ", NULL, NULL));
    UDE_CHECK(strstr(data, "world foo") != NULL);
}

void ude_test_windows(void)
{
    test_terminal_window_lifecycle();
    test_terminal_window_capacity();
    test_terminal_window_draws();
    test_file_manager_window_navigation();
    test_file_manager_window_create_directory();
    test_vim_keybindings();
}
