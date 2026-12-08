/* ReUnix project code; not part of original Research Unix V7. */

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "ude/ude_compositor.h"
#include "ude/ude_fileman_window.h"
#include "ude/ude_terminal_window.h"
#include "ude/ude_theme.h"
#include "ude/ude_wm.h"

#include "test_harness.h"

#define UDE_END_TO_END_WIDTH 800
#define UDE_END_TO_END_HEIGHT 600
#define UDE_PANEL_HEIGHT 24

static void paint_desktop(void *context, ude_framebuffer *framebuffer, ude_rect area)
{
    (void)context;
    ude_fb_fill_rect(framebuffer, area, (ude_color){24, 42, 58});
}

static void paint_panel(void *context, ude_framebuffer *framebuffer)
{
    ude_rect panel = ude_rect_make(0, framebuffer->height - UDE_PANEL_HEIGHT, framebuffer->width,
                                   UDE_PANEL_HEIGHT);
    const char *label = "UDE 0.0.2";

    (void)context;
    ude_fb_fill_rect(framebuffer, panel, (ude_color){16, 24, 34});
    ude_fb_draw_hline(framebuffer, panel.x, panel.y, panel.width, (ude_color){80, 110, 140});
    ude_fb_draw_text(framebuffer, panel.x + 8, panel.y + 8, label, (ude_color){210, 225, 240}, 1,
                     panel);
}

static void dispatch_key(ude_window_manager *manager, char character)
{
    ude_window *window = ude_wm_active_window(manager);
    ude_event event;

    if (window == NULL || window->handle_event == NULL)
        return;

    event = ude_event_make_key(UDE_EVENT_KEY_DOWN, (int)(unsigned char)character, character, 0);
    window->handle_event(window, &event, window->application_context);
}

static void dispatch_keycode(ude_window_manager *manager, int keycode)
{
    ude_window *window = ude_wm_active_window(manager);
    ude_event event;

    if (window == NULL || window->handle_event == NULL)
        return;

    event = ude_event_make_key(UDE_EVENT_KEY_DOWN, keycode, '\0', 0);
    window->handle_event(window, &event, window->application_context);
}

static void type_text(ude_window_manager *manager, const char *text)
{
    for (const char *cursor = text; *cursor != '\0'; cursor++)
        dispatch_key(manager, *cursor);
}

static bool screenshot_matches_desktop(const ude_framebuffer *framebuffer)
{
    ude_color corner;
    ude_color panel;

    if (!ude_fb_get_pixel(framebuffer, framebuffer->width - 1, 0, &corner))
        return false;
    if (!ude_fb_get_pixel(framebuffer, 4, framebuffer->height - UDE_PANEL_HEIGHT / 2, &panel))
        return false;

    return corner.red == 24 && corner.green == 42 && corner.blue == 58 && panel.red == 16 &&
           panel.green == 24 && panel.blue == 34;
}

void ude_test_end_to_end(void)
{
    ude_window_manager manager;
    ude_compositor compositor;
    ude_framebuffer framebuffer;
    ude_window *terminal_window;
    ude_window *fileman_window;
    ude_rect initial_frame;
    char workspace[UDE_PATH_CAPACITY];
    char screenshot_path[UDE_PATH_CAPACITY];
    struct stat screenshot_information;
    int received_bytes = 0;

    snprintf(workspace, sizeof(workspace), "%s/ude-desktop-session", UDE_TEST_OUTPUT_DIR);
    mkdir(workspace, 0777);
    snprintf(screenshot_path, sizeof(screenshot_path), "%s/ude-desktop.ppm", UDE_TEST_OUTPUT_DIR);

    ude_terminal_window_reset();
    ude_fileman_window_reset();
    UDE_CHECK(ude_fb_create(&framebuffer, UDE_END_TO_END_WIDTH, UDE_END_TO_END_HEIGHT,
                            UDE_PIXEL_FORMAT_RGB888));
    ude_wm_init(&manager, ude_rect_make(0, 0, UDE_END_TO_END_WIDTH,
                                        UDE_END_TO_END_HEIGHT - UDE_PANEL_HEIGHT),
                ude_theme_dark());
    ude_compositor_init(&compositor, &framebuffer, &manager, ude_theme_dark());
    ude_compositor_set_background(&compositor, paint_desktop, NULL);
    ude_compositor_set_overlay(&compositor, paint_panel, NULL);

    UDE_CHECK(ude_fileman_window_open(&manager, workspace, NULL, NULL));
    UDE_CHECK(ude_terminal_window_open(&manager, workspace));
    UDE_CHECK_EQUAL_INT(2, ude_wm_visible_window_count(&manager));
    UDE_CHECK(compositor.full_redraw);

    ude_compositor_render(&compositor);
    UDE_CHECK(screenshot_matches_desktop(&framebuffer));
    UDE_CHECK(ude_fb_checksum(&framebuffer) != 0);

    terminal_window = ude_wm_active_window(&manager);
    UDE_CHECK(terminal_window != NULL);
    UDE_CHECK_EQUAL_INT(UDE_WINDOW_KIND_TERMINAL, terminal_window->kind);
    initial_frame = terminal_window->frame;

    ude_wm_pointer_press(&manager, initial_frame.x + 40, initial_frame.y + 8, UDE_MOUSE_BUTTON_LEFT);
    ude_wm_pointer_move(&manager, initial_frame.x + 460, initial_frame.y + 8);
    ude_wm_pointer_release(&manager);
    UDE_CHECK(terminal_window->frame.x == initial_frame.x + 420);
    UDE_CHECK(terminal_window->frame.y == initial_frame.y);
    ude_compositor_mark_damage(&compositor, terminal_window->frame);
    UDE_CHECK(ude_compositor_damage_count(&compositor) > 0);

    ude_wm_move_window(&manager, terminal_window, initial_frame.x, initial_frame.y);

    type_text(&manager, "echo ude-desktop-session-ok\n");
    for (int attempt = 0; attempt < 400 && received_bytes == 0; attempt++) {
        received_bytes = ude_terminal_window_pump_all();
        if (received_bytes == 0)
            ude_platform_sleep_milliseconds(10);
    }
    UDE_CHECK(received_bytes > 0);

    fileman_window = ude_wm_window_by_title(&manager, "Unix Files");
    UDE_CHECK(fileman_window != NULL);
    ude_wm_move_window(&manager, fileman_window, 24, 424);
    ude_wm_focus_window(&manager, fileman_window);
    UDE_CHECK(ude_wm_active_window(&manager) == fileman_window);

    ude_wm_pointer_press(&manager, fileman_window->frame.x + 40, fileman_window->frame.y + 8,
                         UDE_MOUSE_BUTTON_LEFT);
    ude_wm_pointer_move(&manager, fileman_window->frame.x + 60, fileman_window->frame.y + 28);
    ude_wm_pointer_release(&manager);
    UDE_CHECK(ude_wm_active_window(&manager) == fileman_window);

    dispatch_keycode(&manager, UDE_KEY_ESCAPE);
    dispatch_key(&manager, 'r');
    ude_compositor_render(&compositor);

    UDE_CHECK(ude_fb_write_ppm(&framebuffer, screenshot_path));
    UDE_CHECK(stat(screenshot_path, &screenshot_information) == 0);
    UDE_CHECK(screenshot_information.st_size > 1024);

    UDE_CHECK(ude_wm_close_window(&manager, fileman_window));
    UDE_CHECK(ude_wm_close_window(&manager, terminal_window));
    UDE_CHECK_EQUAL_INT(0, ude_wm_visible_window_count(&manager));
    UDE_CHECK_EQUAL_INT(0, ude_terminal_window_count());
    UDE_CHECK_EQUAL_INT(0, ude_fileman_window_count());

    ude_terminal_window_reset();
    ude_fileman_window_reset();
    ude_fb_destroy(&framebuffer);
    rmdir(workspace);
}
