/* ReUnix project code; not part of original Research Unix V7.
 *
 * UCalculator: Galculator-inspired Basic & Scientific Calculator with
 * memory registers, expression history, trigonometry, logarithms, and
 * keyboard input over pure-C11 mw_calcutil.c.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "mw/mw_calcutil.h"
#include "mw/mw_theme.h"
#include "mw/mw_ui.h"

#define CALC_WIDTH 380
#define CALC_HEIGHT 438
#define CALC_GAP 6

typedef struct calc_state {
    mw_app *app;
    char expr[64];
    int len;
    char result[48];
    char history[2][64];
    double mem;
    bool scientific;
} calc_state;

static mw_app calc_app;
static calc_state calc;

static const char *const mem_keys[5] = {"MC", "MR", "M+", "M-", "Sci"};
static const char *const sci_keys[2][5] = {
    {"sqrt", "x^2", "1/x", "pi", "^"},
    {"sin",  "cos", "tan", "ln", "log"}
};
static const char *const base_keys[5][4] = {
    {"C", "(", ")", "/"},
    {"7", "8", "9", "*"},
    {"4", "5", "6", "-"},
    {"1", "2", "3", "+"},
    {"0", ".", "BS", "="}
};

static void push_history(calc_state *state, const char *expr, const char *res)
{
    (void)snprintf(state->history[1], sizeof(state->history[1]), "%s", state->history[0]);
    (void)snprintf(state->history[0], sizeof(state->history[0]), "%s = %s", expr, res);
}

static bool current_val(const calc_state *state, double *out)
{
    char err[32];
    const char *src = (state->expr[0] != '\0') ? state->expr : state->result;
    return mw_calc_eval(src, out, err, (int)sizeof(err));
}

static void set_result_val(calc_state *state, double v, const char *tag)
{
    mw_calc_format(v, state->result, (int)sizeof(state->result));
    push_history(state, tag, state->result);
    (void)snprintf(state->expr, sizeof(state->expr), "%s", state->result);
    state->len = (int)strlen(state->expr);
}

static void calc_evaluate(calc_state *state)
{
    double val = 0.0;
    char err[32];

    if (state->expr[0] == '\0')
        return;
    if (mw_calc_eval(state->expr, &val, err, (int)sizeof(err))) {
        mw_calc_format(val, state->result, (int)sizeof(state->result));
        push_history(state, state->expr, state->result);
    } else {
        (void)snprintf(state->result, sizeof(state->result), "%s", err);
    }
}

static void calc_press(calc_state *state, const char *key)
{
    double v = 0.0;
    bool ok = true;

    if (strcmp(key, "Sci") == 0) {
        state->scientific = !state->scientific;
        return;
    }
    if (strcmp(key, "MC") == 0) {
        state->mem = 0.0;
        return;
    }
    if (strcmp(key, "MR") == 0) {
        mw_calc_format(state->mem, state->expr, (int)sizeof(state->expr));
        state->len = (int)strlen(state->expr);
        return;
    }
    if (strcmp(key, "M+") == 0) {
        if (current_val(state, &v)) state->mem += v;
        return;
    }
    if (strcmp(key, "M-") == 0) {
        if (current_val(state, &v)) state->mem -= v;
        return;
    }
    if (strcmp(key, "C") == 0) {
        state->expr[0] = '\0';
        state->len = 0;
        (void)snprintf(state->result, sizeof(state->result), "0");
        return;
    }
    if (strcmp(key, "BS") == 0) {
        if (state->len > 0)
            state->expr[--state->len] = '\0';
        return;
    }
    if (strcmp(key, "=") == 0) {
        calc_evaluate(state);
        return;
    }
    if (strcmp(key, "pi") == 0) {
        const char *pi_s = "3.141593";
        int plen = (int)strlen(pi_s);
        if (state->len + plen < (int)sizeof(state->expr)) {
            memcpy(state->expr + state->len, pi_s, (size_t)plen + 1U);
            state->len += plen;
        }
        return;
    }
    if (strcmp(key, "sqrt") == 0 || strcmp(key, "x^2") == 0 ||
        strcmp(key, "1/x") == 0 || strcmp(key, "sin") == 0 ||
        strcmp(key, "cos") == 0 || strcmp(key, "tan") == 0 ||
        strcmp(key, "ln") == 0 || strcmp(key, "log") == 0) {
        if (!current_val(state, &v)) {
            (void)snprintf(state->result, sizeof(state->result), "Domain err");
            return;
        }
        if (strcmp(key, "sqrt") == 0) v = mw_calc_sqrt(v, &ok);
        else if (strcmp(key, "x^2") == 0) v = v * v;
        else if (strcmp(key, "1/x") == 0) { if (v == 0.0) ok = false; else v = 1.0 / v; }
        else if (strcmp(key, "sin") == 0) v = mw_calc_sin(v);
        else if (strcmp(key, "cos") == 0) v = mw_calc_cos(v);
        else if (strcmp(key, "tan") == 0) v = mw_calc_tan(v, &ok);
        else if (strcmp(key, "ln") == 0) v = mw_calc_ln(v, &ok);
        else if (strcmp(key, "log") == 0) v = mw_calc_log10(v, &ok);

        if (!ok)
            (void)snprintf(state->result, sizeof(state->result), "Domain err");
        else
            set_result_val(state, v, key);
        return;
    }

    if (state->len + 1 < (int)sizeof(state->expr)) {
        state->expr[state->len++] = key[0];
        state->expr[state->len] = '\0';
    }
}

static void calc_draw(calc_state *state)
{
    const mw_theme_palette *th = mw_theme_current();
    GR_WINDOW_ID wid = state->app->wid;
    int y_cur = 104;
    int r, c;
    char mem_buf[24];

    mw_fill_rect(wid, mw_gc, 0, 0, CALC_WIDTH, CALC_HEIGHT, th->window_bg);

    /* Display & History Card */
    mw_fill_rect(wid, mw_gc, 12, 10, CALC_WIDTH - 24, 86, th->panel);
    mw_frame_rect(wid, mw_gc, 12, 10, CALC_WIDTH - 24, 86, th->accent);
    if (state->history[0][0] != '\0')
        mw_draw_text_limited(wid, mw_gc, 20, 14, state->history[0], 40, th->muted);
    mw_draw_text_limited(wid, mw_gc, 20, 34, state->expr[0] ? state->expr : "0",
                         40, th->accent);
    mw_draw_text_right(wid, mw_gc, CALC_WIDTH - 20, 62,
                       state->result[0] ? state->result : "0", th->panel_text);
    if (state->mem != 0.0) {
        mw_calc_format(state->mem, mem_buf, (int)sizeof(mem_buf));
        mw_draw_text_limited(wid, mw_gc, 20, 64, "M", 2, th->accent2);
    }

    /* Memory + Sci toggle row */
    for (c = 0; c < 5; c++) {
        int bw = (CALC_WIDTH - 24 - 4 * CALC_GAP) / 5;
        int bx = 12 + c * (bw + CALC_GAP);
        bool is_sci = (c == 4 && state->scientific);
        mw_draw_button(wid, mw_gc, bx, y_cur, bw, 28, mem_keys[c], is_sci, is_sci);
    }
    y_cur += 34;

    if (state->scientific) {
        for (r = 0; r < 2; r++) {
            for (c = 0; c < 5; c++) {
                int bw = (CALC_WIDTH - 24 - 4 * CALC_GAP) / 5;
                int bx = 12 + c * (bw + CALC_GAP);
                mw_draw_button(wid, mw_gc, bx, y_cur, bw, 30, sci_keys[r][c], false, false);
            }
            y_cur += 36;
        }
    }

    {
        int avail_h = CALC_HEIGHT - y_cur - 12;
        int bh = (avail_h - 4 * CALC_GAP) / 5;
        int bw = (CALC_WIDTH - 24 - 3 * CALC_GAP) / 4;
        for (r = 0; r < 5; r++) {
            for (c = 0; c < 4; c++) {
                int bx = 12 + c * (bw + CALC_GAP);
                int by = y_cur + r * (bh + CALC_GAP);
                const char *lbl = base_keys[r][c];
                bool accent = (strcmp(lbl, "=") == 0);
                bool op = (c == 3 || (r == 0 && c > 0));
                mw_draw_button(wid, mw_gc, bx, by, bw, bh, lbl, op, accent);
            }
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
        int y_cur = 104;
        int r, c;

        GrSetFocus(app->wid);
        if (y >= y_cur && y < y_cur + 28) {
            int bw = (CALC_WIDTH - 24 - 4 * CALC_GAP) / 5;
            for (c = 0; c < 5; c++) {
                int bx = 12 + c * (bw + CALC_GAP);
                if (x >= bx && x < bx + bw) {
                    calc_press(state, mem_keys[c]);
                    calc_draw(state);
                    return;
                }
            }
        }
        y_cur += 34;

        if (state->scientific) {
            for (r = 0; r < 2; r++) {
                if (y >= y_cur && y < y_cur + 30) {
                    int bw = (CALC_WIDTH - 24 - 4 * CALC_GAP) / 5;
                    for (c = 0; c < 5; c++) {
                        int bx = 12 + c * (bw + CALC_GAP);
                        if (x >= bx && x < bx + bw) {
                            calc_press(state, sci_keys[r][c]);
                            calc_draw(state);
                            return;
                        }
                    }
                }
                y_cur += 36;
            }
        }

        {
            int avail_h = CALC_HEIGHT - y_cur - 12;
            int bh = (avail_h - 4 * CALC_GAP) / 5;
            int bw = (CALC_WIDTH - 24 - 3 * CALC_GAP) / 4;
            for (r = 0; r < 5; r++) {
                for (c = 0; c < 4; c++) {
                    int bx = 12 + c * (bw + CALC_GAP);
                    int by = y_cur + r * (bh + CALC_GAP);
                    if (x >= bx && x < bx + bw && y >= by && y < by + bh) {
                        calc_press(state, base_keys[r][c]);
                        calc_draw(state);
                        return;
                    }
                }
            }
        }
    } else if (event->type == GR_EVENT_TYPE_KEY_DOWN && event->keystroke.wid == app->wid) {
        GR_KEY key = event->keystroke.ch;
        char text[2];

        if (key == MWKEY_ENTER || key == '=') {
            calc_press(state, "=");
        } else if (key == MWKEY_BACKSPACE) {
            calc_press(state, "BS");
        } else if (key == MWKEY_ESCAPE || key == 'c' || key == 'C') {
            calc_press(state, "C");
        } else if ((key >= '0' && key <= '9') || key == '.' || key == '+' ||
                   key == '-' || key == '*' || key == '/' || key == '(' ||
                   key == ')' || key == '^') {
            text[0] = (char)key;
            text[1] = '\0';
            calc_press(state, text);
        }
        calc_draw(state);
    }
}

static void calc_open(mw_app *app)
{
    app->x = 460;
    app->y = 110;
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       CALC_WIDTH, CALC_HEIGHT, MW_COLOR_WINDOW))
        return;
    calc.app = app;
    calc.scientific = true;
    if (calc.result[0] == '\0')
        (void)snprintf(calc.result, sizeof(calc.result), "0");
    GrSetFocus(app->wid);
    calc_draw(&calc);
}

void mw_calc_register(void)
{
    memset(&calc_app, 0, sizeof(calc_app));
    calc_app.id = "calc";
    calc_app.title = "UCalculator";
    calc_app.subtitle = "Basic & scientific calc";
    calc_app.open_window = calc_open;
    calc_app.draw = calc_draw_cb;
    calc_app.event = calc_event;
    calc_app.data = &calc;
    mw_app_register(&calc_app);
}
