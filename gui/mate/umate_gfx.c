/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "umate/umate_gfx.h"
#include "umate/umate_font.h"
#include "umate/umate_theme.h"

#include <stddef.h>
#include <string.h>

static void put_px(umate_canvas *cv, int x, int y, uint32_t color)
{
    int ly;

    if (cv == NULL || cv->pixels == NULL || x < 0 || x >= cv->width)
        return;
    ly = y - cv->band_y;
    if (ly < 0 || ly >= cv->band_h)
        return;
    cv->pixels[(size_t)ly * (size_t)cv->width + (size_t)x] = color;
}

void umate_fill_rect(umate_canvas *cv, int x, int y, int w, int h, uint32_t color)
{
    int x0;
    int x1;
    int y0;
    int y1;
    int yy;

    if (cv == NULL || cv->pixels == NULL || w <= 0 || h <= 0)
        return;
    x0 = x < 0 ? 0 : x;
    x1 = (x + w) > cv->width ? cv->width : (x + w);
    y0 = y < cv->band_y ? cv->band_y : y;
    y1 = (y + h) > (cv->band_y + cv->band_h) ? (cv->band_y + cv->band_h) : (y + h);
    if (x0 >= x1 || y0 >= y1)
        return;

    for (yy = y0; yy < y1; yy++) {
        uint32_t *row = cv->pixels + (size_t)(yy - cv->band_y) * (size_t)cv->width;
        int xx;
        for (xx = x0; xx < x1; xx++)
            row[xx] = color;
    }
}

void umate_frame_rect(umate_canvas *cv, int x, int y, int w, int h, uint32_t color)
{
    if (w <= 0 || h <= 0)
        return;
    umate_fill_rect(cv, x, y, w, 1, color);
    umate_fill_rect(cv, x, y + h - 1, w, 1, color);
    umate_fill_rect(cv, x, y, 1, h, color);
    umate_fill_rect(cv, x + w - 1, y, 1, h, color);
}

static uint32_t lerp_color(uint32_t a, uint32_t b, int num, int den)
{
    int ar = (int)((a >> 16) & 0xFFU);
    int ag = (int)((a >> 8) & 0xFFU);
    int ab = (int)(a & 0xFFU);
    int br = (int)((b >> 16) & 0xFFU);
    int bg = (int)((b >> 8) & 0xFFU);
    int bb = (int)(b & 0xFFU);

    if (den <= 0)
        return a;
    return UMATE_RGB(ar + ((br - ar) * num) / den,
                     ag + ((bg - ag) * num) / den,
                     ab + ((bb - ab) * num) / den);
}

void umate_draw_gradient_v(umate_canvas *cv, int x, int y, int w, int h,
                           uint32_t top, uint32_t bot)
{
    int y0;
    int y1;
    int yy;

    if (cv == NULL || w <= 0 || h <= 0)
        return;
    y0 = y < cv->band_y ? cv->band_y : y;
    y1 = (y + h) > (cv->band_y + cv->band_h) ? (cv->band_y + cv->band_h) : (y + h);
    for (yy = y0; yy < y1; yy++) {
        uint32_t c = lerp_color(top, bot, yy - y, h > 1 ? (h - 1) : 1);
        umate_fill_rect(cv, x, yy, w, 1, c);
    }
}

void umate_draw_text_limited(umate_canvas *cv, int x, int y, const char *text,
                             int max_chars, uint32_t color)
{
    int i;

    if (cv == NULL || text == NULL)
        return;
    if (y + UMATE_FONT_H <= cv->band_y || y >= cv->band_y + cv->band_h)
        return;

    for (i = 0; text[i] != '\0' && (max_chars <= 0 || i < max_chars); i++) {
        const uint8_t *g = umate_font_glyph8((unsigned char)text[i]);
        int gx = x + i * UMATE_FONT_W;
        int row;

        if (gx + UMATE_FONT_W <= 0 || gx >= cv->width)
            continue;
        for (row = 0; row < 8; row++) {
            uint8_t bits = g[row];
            int col;
            if (bits == 0U)
                continue;
            for (col = 0; col < 8; col++) {
                if ((bits & (uint8_t)(0x80U >> col)) != 0U) {
                    put_px(cv, gx + col, y + row * 2, color);
                    put_px(cv, gx + col, y + row * 2 + 1, color);
                }
            }
        }
    }
}

void umate_draw_text(umate_canvas *cv, int x, int y, const char *text, uint32_t color)
{
    umate_draw_text_limited(cv, x, y, text, 0, color);
}

void umate_draw_button(umate_canvas *cv, int x, int y, int w, int h,
                       const char *label, bool active, bool accent)
{
    const umate_theme *th = umate_theme_current();
    uint32_t bg = accent ? th->accent : (active ? th->select : th->button);
    uint32_t fg = (accent || active) ? th->select_text : th->window_text;
    int len;
    int tx;
    int ty;

    umate_fill_rect(cv, x, y, w, h, bg);
    umate_frame_rect(cv, x, y, w, h, accent ? th->accent : th->border);
    if (label == NULL)
        return;
    len = (int)strlen(label);
    tx = x + (w - len * UMATE_FONT_W) / 2;
    if (tx < x + 4)
        tx = x + 4;
    ty = y + (h - UMATE_FONT_H) / 2;
    umate_draw_text_limited(cv, tx, ty, label, (w - 6) / UMATE_FONT_W, fg);
}

void umate_draw_icon(umate_canvas *cv, int x, int y, int size, const char *id)
{
    const umate_theme *th = umate_theme_current();

    if (id == NULL)
        id = "about";
    if (strcmp(id, "files") == 0) {
        umate_fill_rect(cv, x + 2, y + 3, size / 2, 5, UMATE_RGB(232, 184, 72));
        umate_fill_rect(cv, x, y + 6, size, size - 8, UMATE_RGB(218, 165, 58));
        umate_frame_rect(cv, x, y + 6, size, size - 8, UMATE_RGB(162, 118, 34));
    } else if (strcmp(id, "terminal") == 0) {
        umate_fill_rect(cv, x, y + 2, size, size - 4, UMATE_RGB(20, 26, 30));
        umate_frame_rect(cv, x, y + 2, size, size - 4, th->accent);
        umate_draw_text_limited(cv, x + 4, y + 6, ">_", 2, UMATE_RGB(120, 240, 150));
    } else if (strcmp(id, "editor") == 0) {
        umate_fill_rect(cv, x + 2, y, size - 4, size, UMATE_RGB(246, 248, 250));
        umate_frame_rect(cv, x + 2, y, size - 4, size, UMATE_RGB(110, 145, 190));
        umate_fill_rect(cv, x + 6, y + 6, size - 12, 2, UMATE_RGB(60, 110, 180));
        umate_fill_rect(cv, x + 6, y + 11, size - 14, 2, UMATE_RGB(100, 120, 140));
    } else if (strcmp(id, "sysmon") == 0 || strcmp(id, "diskusage") == 0) {
        umate_fill_rect(cv, x, y, size, size, UMATE_RGB(28, 38, 46));
        umate_frame_rect(cv, x, y, size, size, th->accent);
        umate_fill_rect(cv, x + 4, y + size - 10, 4, 6, UMATE_RGB(80, 210, 130));
        umate_fill_rect(cv, x + 10, y + size - 14, 4, 10, UMATE_RGB(80, 175, 240));
        umate_fill_rect(cv, x + 16, y + size - 18, 4, 14, UMATE_RGB(240, 175, 65));
    } else if (strcmp(id, "calc") == 0) {
        umate_fill_rect(cv, x + 2, y, size - 4, size, UMATE_RGB(48, 56, 66));
        umate_frame_rect(cv, x + 2, y, size - 4, size, th->accent);
        umate_fill_rect(cv, x + 5, y + 4, size - 10, 6, UMATE_RGB(170, 220, 185));
    } else if (strcmp(id, "archive") == 0) {
        umate_fill_rect(cv, x, y + 2, size, size - 4, UMATE_RGB(176, 126, 62));
        umate_frame_rect(cv, x, y + 2, size, size - 4, UMATE_RGB(230, 182, 92));
        umate_fill_rect(cv, x + size / 2 - 1, y + 2, 2, size - 4, UMATE_RGB(246, 226, 150));
    } else if (strcmp(id, "paint") == 0 || strcmp(id, "viewer") == 0) {
        umate_fill_rect(cv, x, y + 2, size, size - 4, UMATE_RGB(48, 40, 64));
        umate_frame_rect(cv, x, y + 2, size, size - 4, UMATE_RGB(185, 140, 245));
        umate_fill_rect(cv, x + 5, y + 7, 5, 5, UMATE_RGB(235, 85, 85));
        umate_fill_rect(cv, x + 13, y + 7, 5, 5, UMATE_RGB(95, 220, 135));
    } else {
        umate_fill_rect(cv, x, y, size, size, th->accent);
        umate_frame_rect(cv, x, y, size, size, th->panel_text);
        umate_draw_text_limited(cv, x + 4, y + 4, "U", 1, th->select_text);
    }
}

void umate_draw_cursor(umate_canvas *cv, int mx, int my)
{
    static const char *const cursor_bmp[14] = {
        "X...........",
        "XX..........",
        "XWX.........",
        "XWWX........",
        "XWWWX.......",
        "XWWWWX......",
        "XWWWWWX.....",
        "XWWWWWWX....",
        "XWWWWWWWX...",
        "XWWWWWXXXX..",
        "XWWXWWX.....",
        "XWX.XWWX....",
        "XX..XWWX....",
        ".....XX....."
    };
    int r;
    int c;

    if (cv == NULL || my + 14 <= cv->band_y || my >= cv->band_y + cv->band_h)
        return;
    for (r = 0; r < 14; r++) {
        for (c = 0; c < 12; c++) {
            char ch = cursor_bmp[r][c];
            if (ch == 'X')
                put_px(cv, mx + c, my + r, UMATE_RGB(16, 20, 24));
            else if (ch == 'W')
                put_px(cv, mx + c, my + r, UMATE_RGB(255, 255, 255));
        }
    }
}

void umate_draw_wallpaper(umate_canvas *cv, int wall_idx)
{
    const umate_theme *th = umate_theme_current();

    umate_draw_gradient_v(cv, 0, 0, UMATE_SCREEN_W, UMATE_SCREEN_H,
                          th->desktop_top, th->desktop_bot);
    if (wall_idx == 0) {
        /* MATE Green Waves inspired diagonal geometric ribbon + emblem */
        int y0 = cv->band_y;
        int y1 = cv->band_y + cv->band_h;
        int yy;
        for (yy = y0; yy < y1; yy++) {
            int sx = 540 + (yy - 360) / 2;
            umate_fill_rect(cv, sx, yy, 220, 1, th->accent);
            umate_fill_rect(cv, sx + 220, yy, 320, 1, th->panel_hi);
        }
    } else if (wall_idx == 1) {
        umate_fill_rect(cv, 460, 160, 360, 360, th->panel_hi);
        umate_frame_rect(cv, 444, 144, 392, 392, th->accent);
    } else if (wall_idx == 2) {
        umate_fill_rect(cv, 0, 420, UMATE_SCREEN_W, 300, th->panel);
        umate_fill_rect(cv, 0, 420, UMATE_SCREEN_W, 3, th->accent);
    }
}
