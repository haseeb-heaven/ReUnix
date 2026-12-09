/* ReUnix project code; not part of original Research Unix V7.
 *
 * UCalculator: UDE Calculator with clickable keypad + keyboard input over
 * the pure-C11 expression evaluator (mw_calcutil.c).
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "mw/mw_calcutil.h"
#include "mw/mw_theme.h"
#include "mw/mw_ui.h"

#define CALC_WIDTH 300
#define CALC_HEIGHT 360
#define CALC_PAD_X 14
#define CALC_PAD_Y 96
#define CALC_BTN_W 62
#define CALC_BTN_H 44
#define CALC_GAP 8

typedef struct calc_state {
    mw_app *app;
    char expr[48];
    int len;
    char result[48];
} calc_state;

static mw_app calc_app;
static calc_state calc;

static const char *const calc_keys[5][4] = {
    {"C", "(", ")", "/"},
    {"7", "8", "9", "*"},
    {"4", "5", "6", "-"},
    {"1", "2", "3", "+"},
    {"0", ".", "BS", "="}
};

static void calc_evaluate(calc_state *state)
{
    double val = 0.0;
    char err[32];

    if (mw_calc_eval(state->expr, &val, err, (int)sizeof(err)))
        mw_calc_format(val, state->result, (int)sizeof(state->result));
    else
        (void)snprintf(state->result, sizeof(state->result), "%s", err);
}

static void calc_press(calc_state *state, const char *key)
{
    if (strcmp(key, "C") == 0) {
        state->expr[0] = '\0';
        state->len = 0;
        (void)snprintf(state->result, sizeof(state->result), "0");
    } else if (strcmp(key, "BS") == 0) {
        if (state->len > 0)
            state->expr[--state->len] = '\0';
    } else if (strcmp(key, "=") == 0) {
        calc_evaluate(state);
    } else if (state->len + 1 < (int)sizeof(state->expr)) {
        state->expr[state->len++] = key[0];
        state->expr[state->len] = '\0';
    }
}

static void calc_draw(calc_state *state)
{
    const mw_theme_palette *th = mw_theme_current();
    GR_WINDOW_ID wid = state->app->wid;
    int row;
    int col;

    mw_fill_rect(wid, mw_gc, 0, 0, CALC_WIDTH, CALC_HEIGHT, th->panel);

    /* Display box. */
    mw_fill_rect(wid, mw_gc, 14, 14, CALC_WIDTH - 28, 68, MW_COLOR_TERM_BG);
    mw_frame_rect(wid, mw_gc, 14, 14, CALC_WIDTH - 28, 68, th->accent);
    mw_draw_text_limited(wid, mw_gc, 24, 24,
                         state->expr[0] ? state->expr : "0", 30, th->muted);
    mw_draw_text_right(wid, mw_gc, CALC_WIDTH - 24, 50,
                       state->result[0] ? state->result : "0", MW_COLOR_TERM_FG);

    for (row = 0; row < 5; row++) {
        for (col = 0; col < 4; col++) {
            int x = CALC_PAD_X + col * (CALC_BTN_W + CALC_GAP);
            int y = CALC_PAD_Y + row * (CALC_BTN_H + CALC_GAP);
            const char *lbl = calc_keys[row][col];
            bool accent = (strcmp(lbl, "=") == 0);
            bool active = (col == 3 || row == 0);

            mw_draw_button(wid, mw_gc, x, y, CALC_BTN_W, CALC_BTN_H, lbl, active, accent);
        }
    }
    GrFlush();
}

static void calc_draw_cb(mw_app *app)
{
    calc_draw((calc_state *)app->data);
}

static void calc_event(mw_app *app, GR_EVENT *event)
{
    calc_state *state = (calc_state *)app->data;

    if (event->type == GR_EVENT_TYPE_EXPOSURE && event->exposure.wid == app->wid) {
        calc_draw(state);
    } else if (event->type == GR_EVENT_TYPE_BUTTON_DOWN && event->button.wid == app->wid) {
        int x = event->button.x;
        int y = event->button.y;
        int col = (x - CALC_PAD_X) / (CALC_BTN_W + CALC_GAP);
        int row = (y - CALC_PAD_Y) / (CALC_BTN_H + CALC_GAP);

        GrSetFocus(app->wid);
        if (x >= CALC_PAD_X && y >= CALC_PAD_Y && col >= 0 && col < 4 && row >= 0 && row < 5) {
            calc_press(state, calc_keys[row][col]);
            calc_draw(state);
        }
    } else if (event->type == GR_EVENT_TYPE_KEY_DOWN && event->keystroke.wid == app->wid) {
        GR_KEY ch = event->keystroke.ch;

        if (ch == MWKEY_ENTER || ch == '=') {
            calc_press(state, "=");
        } else if (ch == MWKEY_BACKSPACE) {
            calc_press(state, "BS");
        } else if (ch == MWKEY_ESCAPE || ch == 'c' || ch == 'C') {
            calc_press(state, "C");
        } else if ((ch >= '0' && ch <= '9') || ch == '+' || ch == '-' ||
                   ch == '*' || ch == '/' || ch == '.' || ch == '(' || ch == ')') {
            char tmp[2];
            tmp[0] = (char)ch;
            tmp[1] = '\0';
            calc_press(state, tmp);
        }
        calc_draw(state);
    }
}

static void calc_open(mw_app *app)
{
    calc_state *state = (calc_state *)app->data;

    app->x = 580;
    app->y = 140;
    if (state->result[0] == '\0')
        (void)snprintf(state->result, sizeof(state->result), "0");
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       CALC_WIDTH, CALC_HEIGHT, MW_COLOR_PANEL))
        return;
    calc_draw(state);
}

void mw_calc_register(void)
{
    memset(&calc_app, 0, sizeof(calc_app));
    memset(&calc, 0, sizeof(calc));
    calc.app = &calc_app;
    calc_app.id = "calc";
    calc_app.title = "UCalculator";
    calc_app.subtitle = "Arithmetic evaluator";
    calc_app.open_window = calc_open;
    calc_app.draw = calc_draw_cb;
    calc_app.event = calc_event;
    calc_app.data = &calc;
    mw_app_register(&calc_app);
}
