/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "umate/umate_app.h"
#include "umate/umate_theme.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static umate_app calc_app;
static char calc_disp[32] = "0";
static long calc_acc;
static char calc_op;
static bool calc_fresh = true;

static const char *const calc_keys[16] = {
    "7", "8", "9", "/",
    "4", "5", "6", "*",
    "1", "2", "3", "-",
    "C", "0", "=", "+"
};

static void calc_press(const char *k)
{
    long cur = (long)atoi(calc_disp);

    if (strcmp(k, "C") == 0) {
        calc_acc = 0;
        calc_op = 0;
        calc_fresh = true;
        (void)snprintf(calc_disp, sizeof(calc_disp), "0");
    } else if (strcmp(k, "+") == 0 || strcmp(k, "-") == 0 ||
               strcmp(k, "*") == 0 || strcmp(k, "/") == 0) {
        calc_acc = cur;
        calc_op = k[0];
        calc_fresh = true;
    } else if (strcmp(k, "=") == 0) {
        long res = cur;
        if (calc_op == '+') res = calc_acc + cur;
        else if (calc_op == '-') res = calc_acc - cur;
        else if (calc_op == '*') res = calc_acc * cur;
        else if (calc_op == '/' && cur != 0) res = calc_acc / cur;
        (void)snprintf(calc_disp, sizeof(calc_disp), "%ld", res);
        calc_acc = res;
        calc_op = 0;
        calc_fresh = true;
    } else if (k[0] >= '0' && k[0] <= '9') {
        if (calc_fresh || strcmp(calc_disp, "0") == 0) {
            (void)snprintf(calc_disp, sizeof(calc_disp), "%c", k[0]);
            calc_fresh = false;
        } else if (strlen(calc_disp) + 1U < sizeof(calc_disp)) {
            size_t l = strlen(calc_disp);
            calc_disp[l] = k[0];
            calc_disp[l + 1U] = '\0';
        }
    }
}

static void calc_draw(umate_app *app, umate_canvas *cv, int x, int y, int w, int h)
{
    const umate_theme *th = umate_theme_current();
    int i;

    (void)app;
    umate_fill_rect(cv, x, y, w, h, th->window_bg);
    umate_fill_rect(cv, x + 12, y + 12, w - 24, 48, th->panel);
    umate_frame_rect(cv, x + 12, y + 12, w - 24, 48, th->accent);
    umate_draw_text_limited(cv, x + 20, y + 28, calc_disp, 28, th->panel_text);

    for (i = 0; i < 16; i++) {
        int col = i % 4;
        int row = i / 4;
        bool acc = (col == 3 || strcmp(calc_keys[i], "=") == 0);
        umate_draw_button(cv, x + 12 + col * 68, y + 72 + row * 48, 60, 40,
                          calc_keys[i], false, acc);
    }
}

static void calc_click(umate_app *app, int rx, int ry, int btn, bool dbl)
{
    int col;
    int row;

    (void)app;
    (void)btn;
    (void)dbl;
    if (rx < 12 || ry < 72)
        return;
    col = (rx - 12) / 68;
    row = (ry - 72) / 48;
    if (col >= 0 && col < 4 && row >= 0 && row < 4)
        calc_press(calc_keys[row * 4 + col]);
}

static void calc_key(umate_app *app, uint16_t key, char ascii, uint8_t mods)
{
    char s[2];

    (void)app;
    (void)mods;
    if (key == '\r' || key == '\n' || ascii == '=') {
        calc_press("=");
    } else if (ascii == 'c' || ascii == 'C') {
        calc_press("C");
    } else if ((ascii >= '0' && ascii <= '9') || ascii == '+' || ascii == '-' ||
               ascii == '*' || ascii == '/') {
        s[0] = ascii;
        s[1] = '\0';
        calc_press(s);
    }
}

void umate_calc_register(void)
{
    memset(&calc_app, 0, sizeof(calc_app));
    calc_app.id = "calc";
    calc_app.title = "UCalculator";
    calc_app.subtitle = "MATE-style calculator";
    calc_app.cat = UMATE_CAT_ACCESSORIES;
    calc_app.def_w = 290;
    calc_app.def_h = 280;
    calc_app.draw_cb = calc_draw;
    calc_app.click_cb = calc_click;
    calc_app.key_cb = calc_key;
    umate_app_register(&calc_app);
}
