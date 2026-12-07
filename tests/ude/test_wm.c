/* ReUnix project code; not part of original Research Unix V7. */

#include <string.h>

#include "ude/ude_input.h"
#include "ude/ude_theme.h"
#include "ude/ude_wm.h"

#include "test_harness.h"

static int closed_window_count = 0;

static void record_window_close(ude_window *window, void *context)
{
    (void)window;
    (void)context;
    closed_window_count++;
}

static void test_theme_presets(void)
{
    const ude_theme *dark_theme = ude_theme_dark();
    const ude_theme *light_theme = ude_theme_light();

    UDE_CHECK(dark_theme != NULL && light_theme != NULL);
    UDE_CHECK(strcmp(dark_theme->name, "Midnight") == 0);
    UDE_CHECK(strcmp(light_theme->name, "Paper") == 0);
    UDE_CHECK(dark_theme->panel_height > 0);
    UDE_CHECK(dark_theme->title_height > 0);
    UDE_CHECK(dark_theme->desktop_top.red != light_theme->desktop_top.red);
}

static void test_window_lifecycle_and_stacking(void)
{
    ude_window_manager manager;
    ude_window *first_window;
    ude_window *second_window;

    ude_wm_init(&manager, ude_rect_make(0, 28, 800, 572), ude_theme_dark());
    UDE_CHECK_EQUAL_INT(0, ude_wm_visible_window_count(&manager));
    UDE_CHECK(ude_wm_active_window(&manager) == NULL);

    first_window = ude_wm_create_window(&manager, "Terminal", ude_rect_make(100, 80, 360, 240),
                                        UDE_WINDOW_KIND_TERMINAL);
    UDE_CHECK(first_window != NULL);
    UDE_CHECK_EQUAL_INT(1, ude_wm_visible_window_count(&manager));
    UDE_CHECK(ude_wm_active_window(&manager) == first_window);

    second_window = ude_wm_create_window(&manager, "Files", ude_rect_make(200, 150, 360, 240),
                                         UDE_WINDOW_KIND_FILE_MANAGER);
    UDE_CHECK(second_window != NULL);
    UDE_CHECK(ude_wm_active_window(&manager) == second_window);
    UDE_CHECK(ude_wm_visible_window_at(&manager, 0) == first_window);
    UDE_CHECK(ude_wm_visible_window_at(&manager, 1) == second_window);
    UDE_CHECK(ude_wm_visible_window_at(&manager, 2) == NULL);

    ude_wm_raise_window(&manager, first_window);
    UDE_CHECK(ude_wm_active_window(&manager) == first_window);
    UDE_CHECK(ude_wm_visible_window_at(&manager, 1) == first_window);
    UDE_CHECK(ude_wm_window_by_title(&manager, "Files") == second_window);
    UDE_CHECK(ude_wm_window_by_identifier(&manager, first_window->identifier) == first_window);

    UDE_CHECK(ude_wm_destroy_window(&manager, first_window));
    UDE_CHECK_EQUAL_INT(1, ude_wm_visible_window_count(&manager));
    UDE_CHECK(ude_wm_active_window(&manager) == second_window);
    UDE_CHECK(ude_wm_window_by_identifier(&manager, first_window->identifier) == NULL);
}

static void test_window_hit_testing_and_buttons(void)
{
    ude_window_manager manager;
    ude_window *window;
    ude_rect close_area;
    ude_wm_hit hit;

    ude_wm_init(&manager, ude_rect_make(0, 28, 800, 572), ude_theme_dark());
    window = ude_wm_create_window(&manager, "Hit Test", ude_rect_make(50, 60, 300, 200),
                                  UDE_WINDOW_KIND_GENERIC);
    UDE_CHECK(window != NULL);
    if (window == NULL)
        return;

    hit = ude_wm_hit_test(&manager, 60, 70);
    UDE_CHECK(hit.window == window);
    UDE_CHECK_EQUAL_INT(UDE_WM_HIT_TITLE, hit.region);

    hit = ude_wm_hit_test(&manager, 120, 120);
    UDE_CHECK(hit.window == window);
    UDE_CHECK_EQUAL_INT(UDE_WM_HIT_CONTENT, hit.region);

    close_area = ude_wm_close_button_area(window);
    UDE_CHECK(!ude_rect_is_empty(close_area));
    hit = ude_wm_hit_test(&manager, close_area.x + 2, close_area.y + 2);
    UDE_CHECK_EQUAL_INT(UDE_WM_HIT_CLOSE_BUTTON, hit.region);

    hit = ude_wm_hit_test(&manager, 10, 10);
    UDE_CHECK(hit.window == NULL);
    UDE_CHECK_EQUAL_INT(UDE_WM_HIT_NONE, hit.region);

    window->close = record_window_close;
    closed_window_count = 0;
    UDE_CHECK(ude_wm_pointer_press(&manager, close_area.x + 2, close_area.y + 2,
                                   UDE_MOUSE_BUTTON_LEFT));
    UDE_CHECK_EQUAL_INT(1, closed_window_count);
    UDE_CHECK_EQUAL_INT(0, ude_wm_visible_window_count(&manager));
}

static void test_window_move_resize_and_state(void)
{
    ude_window_manager manager;
    ude_window *window;
    ude_rect title_area;
    ude_rect initial_frame;

    ude_wm_init(&manager, ude_rect_make(0, 28, 800, 572), ude_theme_dark());
    window = ude_wm_create_window(&manager, "Window", ude_rect_make(120, 100, 320, 220),
                                  UDE_WINDOW_KIND_GENERIC);
    UDE_CHECK(window != NULL);
    if (window == NULL)
        return;

    initial_frame = window->frame;
    title_area = ude_wm_window_title_area(window);
    UDE_CHECK(ude_wm_pointer_press(&manager, title_area.x + 30, title_area.y + 8,
                                   UDE_MOUSE_BUTTON_LEFT));
    ude_wm_pointer_move(&manager, title_area.x + 80, title_area.y + 48);
    ude_wm_pointer_release(&manager);
    UDE_CHECK_EQUAL_INT(initial_frame.x + 50, window->frame.x);
    UDE_CHECK_EQUAL_INT(initial_frame.y + 40, window->frame.y);

    ude_wm_resize_window(&manager, window, 400, 260);
    UDE_CHECK_EQUAL_INT(400, window->frame.width);
    UDE_CHECK_EQUAL_INT(260, window->frame.height);
    ude_wm_resize_window(&manager, window, 10, 10);
    UDE_CHECK_EQUAL_INT(UDE_WINDOW_MINIMUM_WIDTH, window->frame.width);
    UDE_CHECK_EQUAL_INT(UDE_WINDOW_MINIMUM_HEIGHT, window->frame.height);

    UDE_CHECK(ude_wm_maximize_window(&manager, window));
    UDE_CHECK_EQUAL_INT(UDE_WINDOW_STATE_MAXIMIZED, window->state);
    UDE_CHECK_EQUAL_INT(manager.work_area.x, window->frame.x);
    UDE_CHECK_EQUAL_INT(manager.work_area.width, window->frame.width);
    UDE_CHECK(ude_wm_restore_window(&manager, window));
    UDE_CHECK_EQUAL_INT(UDE_WINDOW_STATE_NORMAL, window->state);
    UDE_CHECK_EQUAL_INT(UDE_WINDOW_MINIMUM_WIDTH, window->frame.width);

    UDE_CHECK(ude_wm_minimize_window(&manager, window));
    UDE_CHECK_EQUAL_INT(0, ude_wm_visible_window_count(&manager));
    UDE_CHECK(ude_wm_active_window(&manager) == NULL);
    UDE_CHECK(ude_wm_hit_test(&manager, window->frame.x + 5, window->frame.y + 5).window == NULL);
    UDE_CHECK(ude_wm_restore_window(&manager, window));
    UDE_CHECK_EQUAL_INT(1, ude_wm_visible_window_count(&manager));
}

static void test_window_capacity(void)
{
    ude_window_manager manager;
    ude_window *windows[UDE_MAX_WINDOWS];

    ude_wm_init(&manager, ude_rect_make(0, 0, 640, 480), ude_theme_dark());
    for (int index = 0; index < UDE_MAX_WINDOWS; index++) {
        windows[index] = ude_wm_create_window(&manager, "Window", ude_rect_make(10, 10, 200, 120),
                                              UDE_WINDOW_KIND_GENERIC);
        UDE_CHECK(windows[index] != NULL);
    }

    UDE_CHECK(ude_wm_create_window(&manager, "Overflow", ude_rect_make(10, 10, 200, 120),
                                   UDE_WINDOW_KIND_GENERIC) == NULL);
    UDE_CHECK_EQUAL_INT(UDE_MAX_WINDOWS, ude_wm_visible_window_count(&manager));
    UDE_CHECK(ude_wm_destroy_window(&manager, windows[5]));
    UDE_CHECK(ude_wm_create_window(&manager, "Reused", ude_rect_make(10, 10, 200, 120),
                                   UDE_WINDOW_KIND_GENERIC) != NULL);
}

void ude_test_window_manager(void)
{
    test_theme_presets();
    test_window_lifecycle_and_stacking();
    test_window_hit_testing_and_buttons();
    test_window_move_resize_and_state();
    test_window_capacity();
}

static void test_input_fifo_and_wraparound(void)
{
    ude_input_queue queue;
    ude_event event;

    ude_input_init(&queue);
    UDE_CHECK_EQUAL_INT(0, ude_input_count(&queue));
    UDE_CHECK(!ude_input_pop(&queue, &event));

    UDE_CHECK(ude_input_push(&queue, ude_event_make_mouse(UDE_EVENT_MOUSE_DOWN, 10, 20,
                                                          UDE_MOUSE_BUTTON_LEFT)));
    UDE_CHECK(ude_input_push(&queue, ude_event_make_key(UDE_EVENT_KEY_DOWN, 65, 'a',
                                                        UDE_MODIFIER_SHIFT)));
    UDE_CHECK_EQUAL_INT(2, ude_input_count(&queue));

    UDE_CHECK(ude_input_peek(&queue, &event));
    UDE_CHECK_EQUAL_INT(UDE_EVENT_MOUSE_DOWN, event.type);
    UDE_CHECK_EQUAL_INT(10, event.data.mouse.x);
    UDE_CHECK_EQUAL_INT(20, event.data.mouse.y);

    UDE_CHECK(ude_input_pop(&queue, &event));
    UDE_CHECK_EQUAL_INT(UDE_EVENT_MOUSE_DOWN, event.type);
    UDE_CHECK(ude_input_pop(&queue, &event));
    UDE_CHECK_EQUAL_INT(UDE_EVENT_KEY_DOWN, event.type);
    UDE_CHECK_EQUAL_INT('a', event.data.key.character);
    UDE_CHECK_EQUAL_INT(65, event.data.key.keycode);
    UDE_CHECK_EQUAL_INT(UDE_MODIFIER_SHIFT, event.data.key.modifiers);
    UDE_CHECK_EQUAL_INT(0, ude_input_count(&queue));

    for (int index = 0; index < UDE_EVENT_QUEUE_CAPACITY; index++)
        UDE_CHECK(ude_input_push(&queue, ude_event_make_simple(UDE_EVENT_NONE)));
    UDE_CHECK(!ude_input_push(&queue, ude_event_make_simple(UDE_EVENT_QUIT)));
    UDE_CHECK_EQUAL_INT(UDE_EVENT_QUEUE_CAPACITY, ude_input_count(&queue));

    for (int index = 0; index < 100; index++) {
        UDE_CHECK(ude_input_pop(&queue, &event));
        UDE_CHECK_EQUAL_INT(UDE_EVENT_NONE, event.type);
        UDE_CHECK(ude_input_push(&queue, ude_event_make_simple(UDE_EVENT_QUIT)));
    }
    UDE_CHECK_EQUAL_INT(UDE_EVENT_QUEUE_CAPACITY, ude_input_count(&queue));
    UDE_CHECK(ude_input_pop(&queue, &event));
    UDE_CHECK_EQUAL_INT(UDE_EVENT_NONE, event.type);

    ude_input_clear(&queue);
    UDE_CHECK_EQUAL_INT(0, ude_input_count(&queue));
    UDE_CHECK(!ude_input_pop(&queue, &event));
    ude_input_clear(NULL);
    ude_input_init(NULL);
}

void ude_test_input_queue(void)
{
    test_input_fifo_and_wraparound();
}
