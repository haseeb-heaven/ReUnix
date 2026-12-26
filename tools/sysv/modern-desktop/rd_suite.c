/* ReUnix project code; not part of original Research Unix V7 or AT&T System V sources. */
/* rd_suite.c - ReUnix Modern desktop apps: Calculator, Clock & Calendar, Process Monitor. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <math.h>
#include <sys/types.h>
#include <sys/utsname.h>
#include <sys/sysinfo.h>
#include <signal.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include "rd_ui.h"

/* ------------------------------------------------------------------ */
/* Calculator                                                          */
/* ------------------------------------------------------------------ */

static void calc_set_num(Win *w, double v)
{
    snprintf(w->calc_disp, sizeof(w->calc_disp), "%.10g", v);
}

static double calc_apply(double a, double b, int op)
{
    switch (op) {
    case 1: return a + b;
    case 2: return a - b;
    case 3: return a * b;
    case 4: return b != 0.0 ? a / b : 0.0;
    }
    return b;
}

static const char *calc_key(int row, int col)
{
    switch (row) {
    case 0: return col == 0 ? "C" : col == 1 ? "CE" : col == 2 ? "%" : "/";
    case 1: return col == 0 ? "7" : col == 1 ? "8" : col == 2 ? "9" : "*";
    case 2: return col == 0 ? "4" : col == 1 ? "5" : col == 2 ? "6" : "-";
    case 3: return col == 0 ? "1" : col == 1 ? "2" : col == 2 ? "3" : "+";
    case 4: return col == 0 ? "0" : col == 1 ? "" : col == 2 ? "." : "=";
    }
    return "";
}

static void calc_reset(Win *w)
{
    w->calc_op = 0;
    w->calc_err = 0;
    w->calc_enter = 1;
    w->calc_acc = 0.0;
    strcpy(w->calc_disp, "0");
}

static void calc_press(Win *w, const char *k)
{
    if (strcmp(k, "C") == 0) {
        calc_reset(w);
        return;
    }
    if (strcmp(k, "CE") == 0) {
        if (!w->calc_err) {
            w->calc_enter = 1;
            strcpy(w->calc_disp, "0");
        }
        return;
    }
    if (w->calc_err) {
        calc_reset(w);
    }
    if (strcmp(k, "=") == 0) {
        if (w->calc_op) {
            double cur = atof(w->calc_disp);
            double res;
            if (w->calc_op == 4 && cur == 0.0) {
                w->calc_err = 1;
                w->calc_op = 0;
                w->calc_enter = 1;
                strcpy(w->calc_disp, "Error");
                return;
            }
            res = calc_apply(w->calc_acc, cur, w->calc_op);
            w->calc_op = 0;
            w->calc_enter = 1;
            w->calc_acc = res;
            calc_set_num(w, res);
        }
        return;
    }
    if (strcmp(k, "+") == 0 || strcmp(k, "-") == 0 || strcmp(k, "*") == 0 || strcmp(k, "/") == 0) {
        int op = k[0] == '+' ? 1 : k[0] == '-' ? 2 : k[0] == '*' ? 3 : 4;
        double cur = atof(w->calc_disp);
        if (w->calc_op && !w->calc_enter) {
            if (w->calc_op == 4 && cur == 0.0) {
                w->calc_err = 1;
                w->calc_op = 0;
                w->calc_enter = 1;
                strcpy(w->calc_disp, "Error");
                return;
            }
            cur = calc_apply(w->calc_acc, cur, w->calc_op);
            calc_set_num(w, cur);
        }
        w->calc_acc = cur;
        w->calc_op = op;
        w->calc_enter = 1;
        return;
    }
    if (strcmp(k, "%") == 0) {
        calc_set_num(w, atof(w->calc_disp) / 100.0);
        w->calc_enter = 1;
        return;
    }
    if (strcmp(k, ".") == 0) {
        if (w->calc_enter) {
            strcpy(w->calc_disp, "0.");
            w->calc_enter = 0;
            return;
        }
        if (strchr(w->calc_disp, '.') == 0 && strlen(w->calc_disp) < sizeof(w->calc_disp) - 3) strcat(w->calc_disp, ".");
        return;
    }
    if (k[0] >= '0' && k[0] <= '9') {
        if (w->calc_enter) {
            w->calc_disp[0] = k[0];
            w->calc_disp[1] = 0;
            w->calc_enter = 0;
        } else if (strcmp(w->calc_disp, "0") == 0) {
            w->calc_disp[0] = k[0];
            w->calc_disp[1] = 0;
        } else if (strlen(w->calc_disp) < sizeof(w->calc_disp) - 2) {
            size_t l = strlen(w->calc_disp);
            w->calc_disp[l] = k[0];
            w->calc_disp[l + 1] = 0;
        }
    }
}

void app_calc_init(Win *w)
{
    calc_reset(w);
}

static int calc_layout(const Win *w, int *bw, int *bh)
{
    int pad = 14;
    int gap = 8;
    *bw = (w->cw - 2 * pad - 3 * gap) / 4;
    *bh = (w->ch - 126 - 14 - 4 * gap) / 5;
    if (*bh > 62) *bh = 62;
    return pad;
}

void app_calc_draw(Desktop *dt, int idx)
{
    Win *w = &dt->wins[idx];
    RApp *a = &dt->g;
    int row;
    int col;
    int bw;
    int bh;
    int pad = calc_layout(w, &bw, &bh);
    int gap = 8;
    int btop = 126;
    cv_resize(&w->cv, w->cw, w->ch);
    cv_fill_rect(&w->cv, 0, 0, w->cw, w->ch, RD_RGB(13, 18, 27));
    cv_fill_rect(&w->cv, 0, 0, w->cw, 44, RD_RGB(19, 26, 39));
    cv_fill_rect(&w->cv, 0, 43, w->cw, 1, C_BORDER);
    cv_draw_icon(&w->cv, ICON_CALC, 12, 8, 26);
    rd_text_draw(&w->cv, a, RD_FONT_BOLD, 48, 27, "Calculator", C_TEXT, 255);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, w->cw - 16 - rd_text_width(a, RD_FONT_SMALL, "ReUnix Modern"), 27,
                 "ReUnix Modern", C_DIM, 255);

    cv_round_rect_grad(&w->cv, pad, 54, w->cw - 2 * pad, 60, 12, RD_RGB(15, 23, 42), RD_RGB(9, 13, 22));
    cv_round_rect_border(&w->cv, pad, 54, w->cw - 2 * pad, 60, 12, C_BORDER, 255, 1);
    {
        int dw = rd_text_width(a, RD_FONT_HEAD, w->calc_disp);
        rd_text_draw(&w->cv, a, RD_FONT_HEAD, w->cw - pad - 14 - dw, 94, w->calc_disp,
                     w->calc_err ? C_RED : C_TEXT, 255);
    }

    for (row = 0; row < 5; row++) { /* NOSONAR */
        for (col = 0; col < 4; col++) { /* NOSONAR */
            const char *k = calc_key(row, col);
            int bx;
            int by;
            int ww;
            rd_color bg;
            if (k[0] == 0) continue;
            bx = pad + col * (bw + gap);
            by = btop + row * (bh + gap);
            ww = bw;
            if (row == 4 && col == 0) ww = 2 * bw + gap;
            if (row == 0 && col == 0) bg = RD_RGB(112, 42, 42);
            else if (row == 0) bg = RD_RGB(44, 54, 74);
            else if (col == 3) bg = RD_RGB(30, 64, 120);
            else if (row == 4 && col == 3) bg = RD_RGB(22, 101, 52);
            else bg = C_SURFACE2;
            cv_round_rect(&w->cv, bx, by, ww, bh, 10, bg);
            cv_round_rect_border(&w->cv, bx, by, ww, bh, 10, C_BORDER, 200, 1);
            rd_text_draw_center(&w->cv, a, RD_FONT_BOLD, bx + ww / 2, by + bh / 2 + 5, k, C_TEXT, 255);
        }
    }
    rd_present(a, w->client, &w->cv);
}

void app_calc_click(Desktop *dt, int idx, int x, int y, int button)
{
    Win *w = &dt->wins[idx];
    int bw;
    int bh;
    int pad = calc_layout(w, &bw, &bh);
    int gap = 8;
    int btop = 126;
    int col;
    int row;
    (void)button;
    if (y < btop) return;
    row = (y - btop) / (bh + gap);
    if (row < 0 || row > 4) return;
    if (y - (btop + row * (bh + gap)) >= bh) return;
    col = (x - pad) / (bw + gap);
    if (x < pad || col < 0 || col > 3) return;
    if (x - (pad + col * (bw + gap)) >= bw) return;
    if (row == 4 && col == 1) col = 0;
    {
        const char *k = calc_key(row, col);
        if (k[0] == 0) return;
        calc_press(w, k);
    }
    app_calc_draw(dt, idx);
}

void app_calc_key(Desktop *dt, int idx, XKeyEvent *ev)
{
    Win *w = &dt->wins[idx];
    char buf[16];
    KeySym ks = 0;
    XComposeStatus cs;
    int n;
    memset(&cs, 0, sizeof(cs));
    memset(buf, 0, sizeof(buf));
    n = XLookupString(ev, buf, 15, &ks, &cs);
    if (ks == XK_BackSpace) {
        size_t l = strlen(w->calc_disp);
        if (!w->calc_err && !w->calc_enter && l > 1) {
            w->calc_disp[l - 1] = 0;
        }
    } else if (ks == XK_Delete || ks == XK_Escape) {
        calc_reset(w);
    } else if (ks == XK_Return || ks == XK_KP_Enter || ks == XK_equal || ks == XK_KP_Equal) {
        calc_press(w, "=");
    } else if (ks == XK_plus || ks == XK_KP_Add) {
        calc_press(w, "+");
    } else if (ks == XK_minus || ks == XK_KP_Subtract) {
        calc_press(w, "-");
    } else if (ks == XK_asterisk || ks == XK_KP_Multiply) {
        calc_press(w, "*");
    } else if (ks == XK_slash || ks == XK_KP_Divide) {
        calc_press(w, "/");
    } else if (ks == XK_percent) {
        calc_press(w, "%");
    } else if (ks == XK_period || ks == XK_KP_Decimal || ks == XK_comma) {
        calc_press(w, ".");
    } else if (n > 0 && ((buf[0] >= '0' && buf[0] <= '9') || buf[0] == '.' || buf[0] == '+' || buf[0] == '-' ||
                         buf[0] == '*' || buf[0] == '/' || buf[0] == '=' || buf[0] == '%')) {
        char k[2];
        k[0] = buf[0];
        k[1] = 0;
        calc_press(w, k);
    } else {
        return;
    }
    app_calc_draw(dt, idx);
}

/* ------------------------------------------------------------------ */
/* Clock & Calendar                                                    */
/* ------------------------------------------------------------------ */

static const char *month_names[12] = {
    "January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December"
};
static const char *day_names[7] = { "Su", "Mo", "Tu", "We", "Th", "Fr", "Sa" };

static int cal_dow(int y, int m, int d)
{
    int k;
    int j;
    int h;
    if (m < 3) {
        m += 12;
        y -= 1;
    }
    k = y % 100;
    j = y / 100;
    h = (d + (13 * (m + 1)) / 5 + k + k / 4 + j / 4 + 5 * j) % 7;
    return (h + 6) % 7;
}

static int cal_days(int y, int m)
{
    static const int dm[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) return 29;
    return dm[m - 1];
}

static void cal_month(int offset, int *yr, int *mo)
{
    time_t now = time(0);
    struct tm tmv;
    int y;
    int m;
    tmv = *localtime(&now);
    y = tmv.tm_year + 1900;
    m = tmv.tm_mon + 1 + offset;
    while (m <= 0) {
        m += 12;
        y--;
    }
    while (m > 12) {
        m -= 12;
        y++;
    }
    *yr = y;
    *mo = m;
}

void app_clock_init(Win *w)
{
    w->clock_month = 0;
}

void app_clock_draw(Desktop *dt, int idx) /* NOSONAR */
{
    Win *w = &dt->wins[idx];
    RApp *a = &dt->g;
    time_t now = time(0);
    struct tm tmv;
    const struct tm *t = &tmv;
    int cx;
    int cy;
    int r = 88;
    int i;
    int yr;
    int mo;
    int first;
    int days;
    int today;
    int grid_y;
    char buf[64];
    tmv = *localtime(&now);

    cv_resize(&w->cv, w->cw, w->ch);
    cv_fill_rect(&w->cv, 0, 0, w->cw, w->ch, RD_RGB(13, 18, 27));
    cv_fill_rect(&w->cv, 0, 0, w->cw, 44, RD_RGB(19, 26, 39));
    cv_fill_rect(&w->cv, 0, 43, w->cw, 1, C_BORDER);
    cv_draw_icon(&w->cv, ICON_CLOCK, 12, 8, 26);
    rd_text_draw(&w->cv, a, RD_FONT_BOLD, 48, 27, "Clock & Calendar", C_TEXT, 255);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, w->cw - 16 - rd_text_width(a, RD_FONT_SMALL, "ReUnix Modern"), 27,
                 "ReUnix Modern", C_DIM, 255);

    cx = w->cw / 2;
    cy = 154;
    cv_shadow_round(&w->cv, cx - r - 8, cy - r - 8, 2 * r + 16, 2 * r + 16, r + 8, 10, 110);
    cv_circle(&w->cv, cx, cy, r + 7, RD_RGB(38, 50, 70));
    cv_circle_alpha(&w->cv, cx, cy, r, RD_RGB(15, 23, 42), 255);
    for (i = 0; i < 12; i++) { /* NOSONAR */
        float ang = (float)i * 3.14159265f / 6.0f;
        float sn = (float)sin((double)ang);
        float cs = (float)cos((double)ang);
        int x0 = cx + (int)(sn * (float)(r - (i % 3 == 0 ? 14 : 8)));
        int y0 = cy - (int)(cs * (float)(r - (i % 3 == 0 ? 14 : 8)));
        int x1 = cx + (int)(sn * (float)(r - 3));
        int y1 = cy - (int)(cs * (float)(r - 3));
        cv_line_alpha(&w->cv, x0, y0, x1, y1, i % 3 == 0 ? 3 : 1, i % 3 == 0 ? C_TEXT : C_MUTED, 255);
    }
    {
        float hh = (float)(t->tm_hour % 12) + (float)t->tm_min / 60.0f;
        float mm = (float)t->tm_min + (float)t->tm_sec / 60.0f;
        float ss = (float)t->tm_sec;
        float ha = hh * 3.14159265f / 6.0f;
        float ma = mm * 3.14159265f / 30.0f;
        float sa = ss * 3.14159265f / 30.0f;
        cv_line_alpha(&w->cv, cx, cy, cx + (int)(sin((double)ha) * (float)(r * 42 / 100)),
                      cy - (int)(cos((double)ha) * (float)(r * 42 / 100)), 6, C_TEXT, 255);
        cv_line_alpha(&w->cv, cx, cy, cx + (int)(sin((double)ma) * (float)(r * 66 / 100)),
                      cy - (int)(cos((double)ma) * (float)(r * 66 / 100)), 4, C_ACCENT, 255);
        cv_line_alpha(&w->cv, cx, cy, cx + (int)(sin((double)sa) * (float)(r * 76 / 100)),
                      cy - (int)(cos((double)sa) * (float)(r * 76 / 100)), 2, C_RED, 255);
    }
    cv_circle(&w->cv, cx, cy, 6, C_ACCENT);
    cv_circle(&w->cv, cx, cy, 3, C_TEXT);

    snprintf(buf, sizeof(buf), "%02d:%02d:%02d", t->tm_hour, t->tm_min, t->tm_sec);
    rd_text_draw_center(&w->cv, a, RD_FONT_HEAD, cx, cy + r + 38, buf, C_TEXT, 255);
    {
        static const char *wd[7] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
        snprintf(buf, sizeof(buf), "%s, %d %s %d", wd[t->tm_wday], t->tm_mday, month_names[t->tm_mon], t->tm_year + 1900);
    }
    rd_text_draw_center(&w->cv, a, RD_FONT_UI, cx, cy + r + 62, buf, C_MUTED, 255);

    /* calendar */
    cal_month(w->clock_month, &yr, &mo);
    {
        int cal_top = cy + r + 84;
        int cell_w = 44;
        int cell_h = 30;
        int gx = cx - (7 * cell_w) / 2;
        int gy = cal_top;
        rd_text_draw(&w->cv, a, RD_FONT_BOLD, gx + 4, gy + 16, month_names[mo - 1], C_TEXT, 255);
        snprintf(buf, sizeof(buf), "%d", yr);
        rd_text_draw(&w->cv, a, RD_FONT_UI, gx + 12 + rd_text_width(a, RD_FONT_BOLD, month_names[mo - 1]), gy + 16, buf, C_ACCENT, 255);
        /* prev / next / today buttons */
        cv_round_rect(&w->cv, cx + 70, gy - 12, 34, 24, 8, C_SURFACE2);
        rd_text_draw_center(&w->cv, a, RD_FONT_BOLD, cx + 87, gy + 5, "<", C_TEXT, 255);
        cv_round_rect(&w->cv, cx + 110, gy - 12, 34, 24, 8, C_SURFACE2);
        rd_text_draw_center(&w->cv, a, RD_FONT_BOLD, cx + 127, gy + 5, ">", C_TEXT, 255);
        cv_round_rect(&w->cv, cx + 150, gy - 12, 52, 24, 8, RD_RGB(30, 64, 120));
        rd_text_draw_center(&w->cv, a, RD_FONT_SMALL, cx + 176, gy + 4, "Today", C_TEXT, 255);

        grid_y = gy + 28;
        for (i = 0; i < 7; i++) { /* NOSONAR */
            rd_text_draw_center(&w->cv, a, RD_FONT_SMALL, gx + i * cell_w + cell_w / 2, grid_y + 12, day_names[i], C_DIM, 255);
        }
        first = cal_dow(yr, mo, 1);
        days = cal_days(yr, mo);
        today = (w->clock_month == 0) ? t->tm_mday : -1;
        for (i = 0; i < days; i++) { /* NOSONAR */
            int cell = first + i;
            int col = cell % 7;
            int row = cell / 7;
            int px = gx + col * cell_w;
            int py = grid_y + 22 + row * cell_h;
            if (i + 1 == today) {
                cv_round_rect(&w->cv, px + 3, py + 1, cell_w - 6, cell_h - 2, 8, C_ACCENT2);
            }
            snprintf(buf, sizeof(buf), "%d", i + 1);
            rd_text_draw_center(&w->cv, a, (i + 1 == today) ? RD_FONT_BOLD : RD_FONT_UI, px + cell_w / 2, py + 20, buf,
                                (i + 1 == today) ? C_TEXT : C_MUTED, 255);
        }
        (void)grid_y;
    }
    rd_present(a, w->client, &w->cv);
}

void app_clock_click(Desktop *dt, int idx, int x, int y, int button)
{
    Win *w = &dt->wins[idx];
    int cx = w->cw / 2;
    int r = 88;
    int cal_top = 154 + r + 84;
    int gy = cal_top;
    (void)button;
    if (y < gy - 14 || y > gy + 14) return;
    if (x >= cx + 70 && x <= cx + 104) {
        w->clock_month--;
    } else if (x >= cx + 110 && x <= cx + 144) {
        w->clock_month++;
    } else if (x >= cx + 150 && x <= cx + 202) {
        w->clock_month = 0;
    } else {
        return;
    }
    app_clock_draw(dt, idx);
}

/* ------------------------------------------------------------------ */
/* System Monitor: CPU ticks (sysinfo), free memory, ps -ef, kill      */
/* ------------------------------------------------------------------ */

static void proc_scan(Win *w)
{
    FILE *fp;
    char line[512];
    w->nprocs = 0;
    fp = popen("/usr/bin/ps -ef 2>/dev/null", "r");
    if (!fp) return;
    while (fgets(line, sizeof(line), fp) != 0 && w->nprocs < RD_MAX_PROCS) {
        size_t l = strlen(line);
        while (l > 0 && (line[l - 1] == '\n' || line[l - 1] == '\r' || line[l - 1] == ' ')) line[--l] = 0;
        if (l == 0) continue;
        strncpy(w->procs[w->nprocs], line, RD_PROC_LINE - 1);
        w->procs[w->nprocs][RD_PROC_LINE - 1] = 0;
        w->nprocs++;
    }
    pclose(fp);
    w->proc_tick = (long)time(0);
}

static int proc_row_pid(const char *line)
{
    int n = 0;
    int field = 0;
    int val = 0;
    while (line[n]) {
        if (line[n] == ' ' || line[n] == '\t') {
            if (field == 1) return val;
            field++;
            val = 0;
        } else if (line[n] >= '0' && line[n] <= '9') {
            val = val * 10 + (line[n] - '0');
        }
        n++;
    }
    if (field == 1) return val;
    return -1;
}

static void sysmon_sample(Win *w)
{
    struct sysinfo si;
    long du;
    long dk;
    long di;
    long dw;
    long tot;
    int i;
    memset(&si, 0, sizeof(si));
    if (sysinfo(&si) != 0) return;
    du = si.cpu[CPU_USER] - w->prev_cpu[CPU_USER];
    dk = si.cpu[CPU_KERNEL] - w->prev_cpu[CPU_KERNEL];
    di = si.cpu[CPU_IDLE] - w->prev_cpu[CPU_IDLE];
    dw = si.cpu[CPU_WAIT] - w->prev_cpu[CPU_WAIT];
    if (!w->prev_valid) {
        du = si.cpu[CPU_USER];
        dk = si.cpu[CPU_KERNEL];
        di = si.cpu[CPU_IDLE];
        dw = si.cpu[CPU_WAIT];
    }
    tot = du + dk + di + dw;
    if (tot <= 0) tot = 1;
    w->cpu_user = (int)(du * 100 / tot);
    w->cpu_kern = (int)(dk * 100 / tot);
    w->cpu_idle = (int)((di + dw) * 100 / tot);
    for (i = 0; i < CPU_STATES; i++) w->prev_cpu[i] = si.cpu[i];
    w->prev_valid = 1;
    w->memfree_kb = (long)si.pswitch;
    w->swapfree_kb = (long)si.syscall;
}

void app_proc_init(Win *w)
{
    w->proc_scroll = 0;
    w->proc_sel = -1;
    w->nprocs = 0;
    w->prev_valid = 0;
    w->cpu_user = 0;
    w->cpu_kern = 0;
    w->cpu_idle = 100;
    w->memfree_kb = 0;
    w->swapfree_kb = 0;
    proc_scan(w);
    sysmon_sample(w);
}

void app_proc_draw(Desktop *dt, int idx) /* NOSONAR */
{
    Win *w = &dt->wins[idx];
    RApp *a = &dt->g;
    int i;
    int visible;
    int top = 150;
    int row_h = 16;
    int status_h = 26;
    char buf[192];
    struct utsname un;
    cv_resize(&w->cv, w->cw, w->ch);
    cv_fill_rect(&w->cv, 0, 0, w->cw, w->ch, RD_RGB(13, 18, 27));
    cv_fill_rect(&w->cv, 0, 0, w->cw, 44, RD_RGB(19, 26, 39));
    cv_fill_rect(&w->cv, 0, 43, w->cw, 1, C_BORDER);
    cv_draw_icon(&w->cv, ICON_PROC, 12, 8, 26);
    rd_text_draw(&w->cv, a, RD_FONT_BOLD, 48, 27, "System Monitor", C_TEXT, 255);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, w->cw - 16 - rd_text_width(a, RD_FONT_SMALL, "ReUnix Modern"), 27,
                 "ReUnix Modern", C_DIM, 255);

    cv_fill_rect(&w->cv, 0, 44, w->cw, 78, RD_RGB(18, 24, 37));
    cv_fill_rect(&w->cv, 0, 121, w->cw, 1, C_BORDER);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 14, 62, "CPU (SVR4 sysinfo ticks)", C_DIM, 255);
    snprintf(buf, sizeof(buf), "user %d%%   kernel %d%%   idle %d%%", w->cpu_user, w->cpu_kern, w->cpu_idle);
    rd_text_draw(&w->cv, a, RD_FONT_BOLD, 14, 82, buf, C_TEXT, 255);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 14, 101, "Kernel (SVR4 sysinfo)", C_DIM, 255);
    snprintf(buf, sizeof(buf), "context switches %ld   syscalls %ld   processes %d", w->memfree_kb, w->swapfree_kb, w->nprocs);
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 176, 101, buf, C_TEXT, 255);
    if (uname(&un) == 0) {
        cv_round_rect(&w->cv, w->cw - 310, 52, 296, 26, 8, C_SURFACE2);
        snprintf(buf, sizeof(buf), "%s %s %s", un.sysname, un.release, un.machine);
        rd_text_draw_center(&w->cv, a, RD_FONT_SMALL, w->cw - 162, 69, buf, C_MUTED, 255);
    }
    cv_round_rect(&w->cv, w->cw - 110, 86, 96, 26, 8, RD_RGB(30, 64, 120));
    cv_round_rect_border(&w->cv, w->cw - 110, 86, 96, 26, 8, C_ACCENT, 170, 1);
    rd_text_draw_center(&w->cv, a, RD_FONT_BOLD, w->cw - 62, 104, "Refresh", C_TEXT, 255);
    cv_round_rect(&w->cv, w->cw - 210, 86, 90, 26, 8, RD_RGB(112, 42, 42));
    rd_text_draw_center(&w->cv, a, RD_FONT_BOLD, w->cw - 165, 104, "Kill PID", C_TEXT, 255);

    visible = (w->ch - top - status_h - 6) / row_h;
    if (visible < 1) visible = 1;
    if (w->proc_scroll > w->nprocs - visible) w->proc_scroll = w->nprocs - visible;
    if (w->proc_scroll < 0) w->proc_scroll = 0;
    for (i = 0; i < visible; i++) { /* NOSONAR */
        int li = w->proc_scroll + i;
        int yy = top + i * row_h;
        if (li >= w->nprocs) break;
        if (li == w->proc_sel) cv_round_rect_alpha(&w->cv, 6, yy + 1, w->cw - 12, row_h - 1, 4, C_ACCENT2, 85);
        if (li == 0) {
            rd_text_draw(&w->cv, a, RD_FONT_SMALL, 14, yy + 12, w->procs[li], C_ACCENT, 255);
        } else {
            rd_text_draw_n(&w->cv, a, RD_FONT_MONO, 14, yy + 12, w->procs[li], w->cw - 30, C_TEXT, 255);
        }
    }
    cv_fill_rect(&w->cv, 0, w->ch - status_h, w->cw, status_h, RD_RGB(11, 15, 23));
    cv_fill_rect(&w->cv, 0, w->ch - status_h, w->cw, 1, C_BORDER);
    if (w->proc_sel >= 0 && w->proc_sel < w->nprocs) {
        int pid = proc_row_pid(w->procs[w->proc_sel]);
        snprintf(buf, sizeof(buf), "%d processes  |  selected PID %d  |  updated %ld", w->nprocs, pid, w->proc_tick);
    } else {
        snprintf(buf, sizeof(buf), "%d processes  |  click a row to select  |  /usr/bin/ps -ef  |  updated %ld", w->nprocs, w->proc_tick);
    }
    rd_text_draw(&w->cv, a, RD_FONT_SMALL, 14, w->ch - 9, buf, C_MUTED, 255);
    rd_present(a, w->client, &w->cv);
}

void app_proc_click(Desktop *dt, int idx, int x, int y, int button)
{
    Win *w = &dt->wins[idx];
    (void)button;
    if (y >= 52 && y <= 78 && x >= w->cw - 110 && x <= w->cw - 14) {
        proc_scan(w);
        sysmon_sample(w);
        app_proc_draw(dt, idx);
        return;
    }
    if (y >= 86 && y <= 112 && x >= w->cw - 210 && x <= w->cw - 120) {
        if (w->proc_sel >= 0 && w->proc_sel < w->nprocs) {
            int pid = proc_row_pid(w->procs[w->proc_sel]);
            if (pid > 1 && pid != (int)getpid()) {
                (void)kill((pid_t)pid, SIGTERM);
            }
        }
        proc_scan(w);
        sysmon_sample(w);
        app_proc_draw(dt, idx);
        return;
    }
    if (y >= 150) {
        int row = (y - 150) / 16 + w->proc_scroll;
        if (row >= 0 && row < w->nprocs) {
            w->proc_sel = row;
            sysmon_sample(w);
            app_proc_draw(dt, idx);
        }
        return;
    }
    if (y >= 122 && y < 150) {
        proc_scan(w);
        sysmon_sample(w);
        app_proc_draw(dt, idx);
    }
}

void app_proc_key(Desktop *dt, int idx, XKeyEvent *ev)
{
    Win *w = &dt->wins[idx];
    KeySym ks = 0;
    XComposeStatus cs;
    char buf[8];
    memset(&cs, 0, sizeof(cs));
    (void)XLookupString(ev, buf, 7, &ks, &cs);
    if (ks == XK_Up) { if (w->proc_sel > 0) w->proc_sel--; }
    else if (ks == XK_Down) { if (w->proc_sel + 1 < w->nprocs) w->proc_sel++; }
    else if (ks == XK_Delete) {
        if (w->proc_sel >= 0 && w->proc_sel < w->nprocs) {
            int pid = proc_row_pid(w->procs[w->proc_sel]);
            if (pid > 1 && pid != (int)getpid()) (void)kill((pid_t)pid, SIGTERM);
            proc_scan(w);
        }
    } else return;
    app_proc_draw(dt, idx);
}
