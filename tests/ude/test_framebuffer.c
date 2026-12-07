/* ReUnix project code; not part of original Research Unix V7. */

#include "ude/ude_fb.h"
#include "ude/ude_font.h"

#include "test_harness.h"

static void test_font_metrics(void)
{
    uint8_t rows[UDE_FONT_GLYPH_HEIGHT];
    bool any_pixel_set = false;

    UDE_CHECK(ude_font_get_glyph('A', rows));
    for (int row = 0; row < UDE_FONT_GLYPH_HEIGHT; row++) {
        if (rows[row] != 0)
            any_pixel_set = true;
        UDE_CHECK(rows[row] <= 0x1F);
    }
    UDE_CHECK(any_pixel_set);
    UDE_CHECK(!ude_font_get_glyph('\n', rows));
    UDE_CHECK(!ude_font_get_glyph((char)127, rows));
    UDE_CHECK_EQUAL_INT(6, ude_font_advance(1));
    UDE_CHECK_EQUAL_INT(12, ude_font_advance(2));
    UDE_CHECK_EQUAL_INT(7, ude_font_text_height(1));
    UDE_CHECK_EQUAL_INT(18, ude_font_text_width("UDE", 1));
    UDE_CHECK_EQUAL_INT(0, ude_font_text_width(NULL, 1));
}

static void test_framebuffer_pixels_and_checksum(void)
{
    ude_framebuffer framebuffer;
    ude_color pixel;
    uint32_t initial_checksum;
    uint32_t changed_checksum;

    UDE_CHECK(ude_fb_create(&framebuffer, 64, 48, UDE_PIXEL_FORMAT_RGB888));
    if (framebuffer.pixels == NULL)
        return;
    UDE_CHECK_EQUAL_INT(64, framebuffer.width);
    UDE_CHECK_EQUAL_INT(48, framebuffer.height);
    UDE_CHECK_EQUAL_INT(192, framebuffer.pitch);

    initial_checksum = ude_fb_checksum(&framebuffer);
    ude_fb_clear(&framebuffer, (ude_color){20, 40, 60});
    changed_checksum = ude_fb_checksum(&framebuffer);
    UDE_CHECK(initial_checksum != changed_checksum);

    ude_fb_put_pixel(&framebuffer, 10, 12, (ude_color){201, 55, 9});
    UDE_CHECK(ude_fb_get_pixel(&framebuffer, 10, 12, &pixel));
    UDE_CHECK_EQUAL_INT(201, pixel.red);
    UDE_CHECK_EQUAL_INT(55, pixel.green);
    UDE_CHECK_EQUAL_INT(9, pixel.blue);

    UDE_CHECK(!ude_fb_get_pixel(&framebuffer, 64, 12, &pixel));
    UDE_CHECK(!ude_fb_get_pixel(&framebuffer, -1, 12, &pixel));
    changed_checksum = ude_fb_checksum(&framebuffer);
    ude_fb_put_pixel(&framebuffer, -4, -4, (ude_color){255, 255, 255});
    ude_fb_put_pixel(&framebuffer, 64, 12, (ude_color){255, 255, 255});
    UDE_CHECK(ude_fb_checksum(&framebuffer) == changed_checksum);
    ude_fb_destroy(&framebuffer);
}

static void test_framebuffer_clipping(void)
{
    ude_framebuffer framebuffer;
    ude_color pixel;

    UDE_CHECK(ude_fb_create(&framebuffer, 32, 24, UDE_PIXEL_FORMAT_RGB888));
    if (framebuffer.pixels == NULL)
        return;
    ude_fb_clear(&framebuffer, (ude_color){0, 0, 0});
    ude_fb_fill_rect(&framebuffer, ude_rect_make(-5, -5, 12, 12), (ude_color){255, 0, 0});

    UDE_CHECK(ude_fb_get_pixel(&framebuffer, 0, 0, &pixel));
    UDE_CHECK_EQUAL_INT(255, pixel.red);
    UDE_CHECK(ude_fb_get_pixel(&framebuffer, 6, 6, &pixel));
    UDE_CHECK_EQUAL_INT(255, pixel.red);
    UDE_CHECK(ude_fb_get_pixel(&framebuffer, 7, 7, &pixel));
    UDE_CHECK_EQUAL_INT(0, pixel.red);

    ude_fb_draw_outline(&framebuffer, ude_rect_make(2, 2, 10, 8), 1, (ude_color){0, 255, 0});
    UDE_CHECK(ude_fb_get_pixel(&framebuffer, 2, 2, &pixel));
    UDE_CHECK_EQUAL_INT(255, pixel.green);
    UDE_CHECK(ude_fb_get_pixel(&framebuffer, 3, 3, &pixel));
    UDE_CHECK_EQUAL_INT(0, pixel.green);
    ude_fb_destroy(&framebuffer);
}

static void test_framebuffer_text_and_ppm(void)
{
    ude_framebuffer framebuffer;
    uint32_t empty_checksum;
    uint32_t text_checksum;
    FILE *ppm_file;
    char magic[3] = {0, 0, 0};
    int width = 0;
    int height = 0;

    UDE_CHECK(ude_fb_create(&framebuffer, 80, 30, UDE_PIXEL_FORMAT_RGB888));
    if (framebuffer.pixels == NULL)
        return;
    ude_fb_clear(&framebuffer, (ude_color){10, 10, 16});
    empty_checksum = ude_fb_checksum(&framebuffer);
    ude_fb_draw_text(&framebuffer, 2, 2, "ReUnix", (ude_color){240, 240, 240}, 1,
                     ude_rect_make(0, 0, 80, 30));
    text_checksum = ude_fb_checksum(&framebuffer);
    UDE_CHECK(empty_checksum != text_checksum);

    UDE_CHECK(ude_fb_write_ppm(&framebuffer, UDE_TEST_OUTPUT_DIR "/font_test.ppm"));
    ppm_file = fopen(UDE_TEST_OUTPUT_DIR "/font_test.ppm", "rb");
    UDE_CHECK(ppm_file != NULL);
    if (ppm_file != NULL) {
        UDE_CHECK(fscanf(ppm_file, "%2s %d %d", magic, &width, &height) == 3);
        UDE_CHECK(magic[0] == 'P' && magic[1] == '6');
        UDE_CHECK_EQUAL_INT(80, width);
        UDE_CHECK_EQUAL_INT(30, height);
        fclose(ppm_file);
    }

    UDE_CHECK(!ude_fb_write_ppm(&framebuffer, "/nonexistent-directory/ude.ppm"));
    ude_fb_destroy(&framebuffer);
}

static void test_framebuffer_rgb565(void)
{
    ude_framebuffer framebuffer;
    uint8_t backing_buffer[16 * 8 * 2];
    ude_color pixel;

    UDE_CHECK(ude_fb_wrap(&framebuffer, backing_buffer, 16, 8, 16 * 2, UDE_PIXEL_FORMAT_RGB565));
    if (framebuffer.pixels == NULL)
        return;
    UDE_CHECK(!framebuffer.owns_pixels);
    ude_fb_clear(&framebuffer, (ude_color){0, 0, 0});
    ude_fb_put_pixel(&framebuffer, 4, 4, (ude_color){255, 128, 0});
    UDE_CHECK(ude_fb_get_pixel(&framebuffer, 4, 4, &pixel));
    UDE_CHECK(pixel.red >= 240);
    UDE_CHECK(pixel.green >= 120 && pixel.green <= 136);
    UDE_CHECK(pixel.blue == 0);

    UDE_CHECK(!ude_fb_wrap(&framebuffer, backing_buffer, 16, 8, 16, UDE_PIXEL_FORMAT_RGB565));
    UDE_CHECK(!ude_fb_create(&framebuffer, 0, 10, UDE_PIXEL_FORMAT_RGB888));
    ude_fb_destroy(&framebuffer);
}

void ude_test_framebuffer(void)
{
    test_font_metrics();
    test_framebuffer_pixels_and_checksum();
    test_framebuffer_clipping();
    test_framebuffer_text_and_ppm();
    test_framebuffer_rgb565();
}
