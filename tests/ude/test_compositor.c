/* ReUnix project code; not part of original Research Unix V7. */

#include "ude/ude_compositor.h"

#include "test_harness.h"

static ude_rect last_content_area;
static int content_draw_count = 0;

static void draw_test_background(void *context, ude_framebuffer *framebuffer, ude_rect area)
{
    (void)context;
    ude_fb_fill_gradient(framebuffer, area, (ude_color){70, 100, 130}, (ude_color){20, 30, 50});
}

static void draw_test_overlay(void *context, ude_framebuffer *framebuffer)
{
    (void)context;
    ude_fb_fill_rect(framebuffer, ude_rect_make(0, 0, 5, 5), (ude_color){255, 0, 0});
}

static void draw_test_content(ude_window *window, ude_framebuffer *framebuffer,
                              ude_rect content_area, void *context)
{
    (void)window;
    (void)context;
    last_content_area = content_area;
    content_draw_count++;
    ude_fb_fill_rect(framebuffer, content_area, (ude_color){250, 250, 250});
    ude_fb_fill_rect(framebuffer, ude_rect_make(content_area.x + 4, content_area.y + 4, 8, 8),
                     (ude_color){10, 180, 90});
}

static void test_compositor_rendering(void)
{
    ude_framebuffer framebuffer;
    ude_window_manager manager;
    ude_compositor compositor;
    ude_window *window;
    ude_color pixel;
    uint32_t first_checksum;
    uint32_t second_checksum;

    UDE_CHECK(ude_fb_create(&framebuffer, 400, 300, UDE_PIXEL_FORMAT_RGB888));
    if (framebuffer.pixels == NULL)
        return;

    ude_wm_init(&manager, ude_rect_make(0, 0, 400, 300), ude_theme_dark());
    ude_compositor_init(&compositor, &framebuffer, &manager, ude_theme_dark());
    UDE_CHECK(compositor.full_redraw);
    ude_compositor_set_background(&compositor, draw_test_background, NULL);
    ude_compositor_set_overlay(&compositor, draw_test_overlay, NULL);

    window = ude_wm_create_window(&manager, "Compositor", ude_rect_make(40, 50, 220, 160),
                                  UDE_WINDOW_KIND_GENERIC);
    UDE_CHECK(window != NULL);
    if (window == NULL) {
        ude_fb_destroy(&framebuffer);
        return;
    }
    window->draw = draw_test_content;

    content_draw_count = 0;
    ude_compositor_render(&compositor);
    UDE_CHECK_EQUAL_INT(1, compositor.frame_count);
    UDE_CHECK_EQUAL_INT(1, content_draw_count);
    UDE_CHECK(!compositor.full_redraw);
    UDE_CHECK_EQUAL_INT(0, ude_compositor_damage_count(&compositor));
    UDE_CHECK_EQUAL_INT(window->frame.x + 1, last_content_area.x);
    UDE_CHECK_EQUAL_INT(window->frame.y + ude_theme_dark()->title_height, last_content_area.y);

    first_checksum = ude_fb_checksum(&framebuffer);
    ude_compositor_render(&compositor);
    second_checksum = ude_fb_checksum(&framebuffer);
    UDE_CHECK_EQUAL_INT(first_checksum, second_checksum);
    UDE_CHECK_EQUAL_INT(2, compositor.frame_count);

    UDE_CHECK(ude_fb_get_pixel(&framebuffer, window->frame.x + 20,
                               window->frame.y + 40, &pixel));
    UDE_CHECK_EQUAL_INT(250, pixel.red);
    UDE_CHECK(ude_fb_get_pixel(&framebuffer, 2, 2, &pixel));
    UDE_CHECK_EQUAL_INT(255, pixel.red);

    UDE_CHECK(ude_fb_get_pixel(&framebuffer, window->frame.x + 5, window->frame.y + 5, &pixel));
    UDE_CHECK_EQUAL_INT(ude_theme_dark()->title_background.red, pixel.red);

    ude_fb_destroy(&framebuffer);
}

static void test_compositor_focus_and_damage(void)
{
    ude_framebuffer framebuffer;
    ude_window_manager manager;
    ude_compositor compositor;
    ude_window *first_window;
    ude_window *second_window;
    ude_color active_title_pixel;
    ude_color inactive_title_pixel;

    UDE_CHECK(ude_fb_create(&framebuffer, 320, 240, UDE_PIXEL_FORMAT_RGB888));
    if (framebuffer.pixels == NULL)
        return;

    ude_wm_init(&manager, ude_rect_make(0, 0, 320, 240), ude_theme_dark());
    ude_compositor_init(&compositor, &framebuffer, &manager, ude_theme_dark());
    ude_compositor_set_background(&compositor, draw_test_background, NULL);

    first_window = ude_wm_create_window(&manager, "One", ude_rect_make(20, 20, 200, 140),
                                        UDE_WINDOW_KIND_GENERIC);
    second_window = ude_wm_create_window(&manager, "Two", ude_rect_make(80, 70, 200, 140),
                                         UDE_WINDOW_KIND_GENERIC);
    UDE_CHECK(first_window != NULL && second_window != NULL);
    if (first_window == NULL || second_window == NULL) {
        ude_fb_destroy(&framebuffer);
        return;
    }

    ude_compositor_render(&compositor);
    UDE_CHECK(ude_fb_get_pixel(&framebuffer, first_window->frame.x + 60,
                               first_window->frame.y + 5, &inactive_title_pixel));
    UDE_CHECK_EQUAL_INT(ude_theme_dark()->title_background_inactive.red,
                        inactive_title_pixel.red);

    ude_wm_focus_window(&manager, second_window);
    ude_compositor_mark_damage(&compositor, ude_rect_make(0, 0, 10, 10));
    UDE_CHECK_EQUAL_INT(1, ude_compositor_damage_count(&compositor));
    ude_compositor_render(&compositor);
    UDE_CHECK_EQUAL_INT(0, ude_compositor_damage_count(&compositor));

    UDE_CHECK(ude_fb_get_pixel(&framebuffer, second_window->frame.x + 60,
                               second_window->frame.y + 5, &active_title_pixel));
    UDE_CHECK_EQUAL_INT(ude_theme_dark()->title_background.red, active_title_pixel.red);

    ude_compositor_invalidate_all(&compositor);
    UDE_CHECK(compositor.full_redraw);
    for (int index = 0; index < UDE_MAX_DAMAGE_REGIONS; index++)
        ude_compositor_mark_damage(&compositor, ude_rect_make(0, 0, 1, 1));
    UDE_CHECK_EQUAL_INT(0, ude_compositor_damage_count(&compositor));

    ude_compositor_render(&compositor);
    for (int index = 0; index < UDE_MAX_DAMAGE_REGIONS + 4; index++)
        ude_compositor_mark_damage(&compositor, ude_rect_make(index, index, 2, 2));
    UDE_CHECK(compositor.full_redraw);
    UDE_CHECK_EQUAL_INT(0, ude_compositor_damage_count(&compositor));

    ude_fb_destroy(&framebuffer);
}

static void test_compositor_rgb565(void)
{
    ude_framebuffer framebuffer;
    ude_window_manager manager;
    ude_compositor compositor;
    ude_window *window;

    UDE_CHECK(ude_fb_create(&framebuffer, 160, 120, UDE_PIXEL_FORMAT_RGB565));
    if (framebuffer.pixels == NULL)
        return;

    ude_wm_init(&manager, ude_rect_make(0, 0, 160, 120), ude_theme_light());
    ude_compositor_init(&compositor, &framebuffer, &manager, ude_theme_light());
    window = ude_wm_create_window(&manager, "Small", ude_rect_make(10, 10, 120, 80),
                                  UDE_WINDOW_KIND_GENERIC);
    UDE_CHECK(window != NULL);
    ude_compositor_render(&compositor);
    UDE_CHECK(ude_fb_checksum(&framebuffer) != 0);

    ude_compositor_render(NULL);
    ude_compositor_invalidate_all(NULL);
    ude_compositor_mark_damage(NULL, ude_rect_make(0, 0, 1, 1));
    ude_compositor_draw_window_frame(&compositor, NULL);
    UDE_CHECK_EQUAL_INT(1, compositor.frame_count);

    ude_fb_destroy(&framebuffer);
}

void ude_test_compositor(void)
{
    test_compositor_rendering();
    test_compositor_focus_and_damage();
    test_compositor_rgb565();
}
