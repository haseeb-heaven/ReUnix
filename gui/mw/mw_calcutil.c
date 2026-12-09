/* ReUnix project code; not part of original Research Unix V7.
 *
 * Pure-C11 recursive-descent arithmetic expression evaluator for KCalc-style
 * ReUnix Calculator.
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "mw/mw_calcutil.h"

typedef struct calc_parser {
    const char *p;
    const char *err;
} calc_parser;

static void skip_ws(calc_parser *ps)
{
    while (*ps->p == ' ' || *ps->p == '\t')
        ps->p++;
}

static double parse_expr(calc_parser *ps);

static double parse_number(calc_parser *ps)
{
    double val = 0.0;
    double frac = 0.1;
    bool has_digit = false;

    skip_ws(ps);
    while (*ps->p >= '0' && *ps->p <= '9') {
        val = val * 10.0 + (double)(*ps->p - '0');
        ps->p++;
        has_digit = true;
    }
    if (*ps->p == '.') {
        ps->p++;
        while (*ps->p >= '0' && *ps->p <= '9') {
            val += (double)(*ps->p - '0') * frac;
            frac *= 0.1;
            ps->p++;
            has_digit = true;
        }
    }
    if (!has_digit && ps->err == NULL)
        ps->err = "Syntax error";
    return val;
}

static double parse_factor(calc_parser *ps)
{
    double val;

    skip_ws(ps);
    if (*ps->p == '-') {
        ps->p++;
        return -parse_factor(ps);
    }
    if (*ps->p == '+') {
        ps->p++;
        return parse_factor(ps);
    }
    if (*ps->p == '(') {
        ps->p++;
        val = parse_expr(ps);
        skip_ws(ps);
        if (*ps->p == ')') {
            ps->p++;
        } else if (ps->err == NULL) {
            ps->err = "Missing ')'";
        }
        return val;
    }
    return parse_number(ps);
}

static double parse_power(calc_parser *ps)
{
    double base = parse_factor(ps);

    skip_ws(ps);
    if (*ps->p == '^') {
        double exp;
        ps->p++;
        exp = parse_power(ps);
        return mw_calc_pow_int(base, (int)exp);
    }
    return base;
}

static double parse_term(calc_parser *ps)
{
    double left = parse_power(ps);

    for (;;) {
        char op;
        double right;

        skip_ws(ps);
        op = *ps->p;
        if (op != '*' && op != '/')
            break;
        ps->p++;
        right = parse_power(ps);
        if (op == '*') {
            left *= right;
        } else {
            if (right == 0.0) {
                if (ps->err == NULL)
                    ps->err = "Div by 0";
                return 0.0;
            }
            left /= right;
        }
    }
    return left;
}

static double parse_expr(calc_parser *ps)
{
    double left = parse_term(ps);

    for (;;) {
        char op;
        double right;

        skip_ws(ps);
        op = *ps->p;
        if (op != '+' && op != '-')
            break;
        ps->p++;
        right = parse_term(ps);
        if (op == '+')
            left += right;
        else
            left -= right;
    }
    return left;
}

bool mw_calc_eval(const char *expr, double *out_val, char *err_buf, int err_cap)
{
    calc_parser ps;
    double result;

    if (expr == NULL || out_val == NULL)
        return false;
    ps.p = expr;
    ps.err = NULL;
    skip_ws(&ps);
    if (*ps.p == '\0') {
        *out_val = 0.0;
        if (err_buf != NULL && err_cap > 0)
            err_buf[0] = '\0';
        return true;
    }
    result = parse_expr(&ps);
    skip_ws(&ps);
    if (ps.err == NULL && *ps.p != '\0')
        ps.err = "Syntax error";
    if (ps.err != NULL) {
        if (err_buf != NULL && err_cap > 0)
            (void)snprintf(err_buf, (size_t)err_cap, "%s", ps.err);
        return false;
    }
    *out_val = result;
    if (err_buf != NULL && err_cap > 0)
        err_buf[0] = '\0';
    return true;
}

void mw_calc_format(double val, char *out_buf, int out_cap)
{
    long long whole;
    long long frac_scaled;
    double abs_val;
    int neg = 0;
    char frac_buf[8];
    int len;

    if (out_buf == NULL || out_cap <= 0)
        return;
    if (val < 0.0) {
        neg = 1;
        abs_val = -val;
    } else {
        abs_val = val;
    }
    if (abs_val > 1e14) {
        (void)snprintf(out_buf, (size_t)out_cap, "Overflow");
        return;
    }
    whole = (long long)abs_val;
    frac_scaled = (long long)((abs_val - (double)whole) * 1000000.0 + 0.5);
    if (frac_scaled >= 1000000LL) {
        whole += 1;
        frac_scaled -= 1000000LL;
    }
    if (frac_scaled == 0LL) {
        (void)snprintf(out_buf, (size_t)out_cap, "%s%lld",
                       (neg && whole != 0LL) ? "-" : "", whole);
        return;
    }
    (void)snprintf(frac_buf, sizeof(frac_buf), "%06lld", frac_scaled);
    len = (int)strlen(frac_buf);
    while (len > 0 && frac_buf[len - 1] == '0')
        frac_buf[--len] = '\0';
    (void)snprintf(out_buf, (size_t)out_cap, "%s%lld.%s", neg ? "-" : "", whole, frac_buf);
}

double mw_calc_pow_int(double base, int exp)
{
    double r = 1.0;
    bool neg = exp < 0;
    int i;

    if (neg)
        exp = -exp;
    for (i = 0; i < exp && i < 64; i++)
        r *= base;
    if (neg)
        return (r != 0.0) ? (1.0 / r) : 0.0;
    return r;
}

double mw_calc_sqrt(double x, bool *ok)
{
    double g;
    int i;

    if (x < 0.0) {
        if (ok != NULL) *ok = false;
        return 0.0;
    }
    if (ok != NULL) *ok = true;
    if (x == 0.0)
        return 0.0;
    g = x > 1.0 ? x * 0.5 : 1.0;
    for (i = 0; i < 24; i++)
        g = 0.5 * (g + x / g);
    return g;
}

static double wrap_rad(double x)
{
    const double two_pi = 2.0 * MW_CALC_PI;
    while (x > MW_CALC_PI) x -= two_pi;
    while (x < -MW_CALC_PI) x += two_pi;
    return x;
}

double mw_calc_sin(double rad)
{
    double x = wrap_rad(rad);
    double term = x;
    double sum = x;
    int n;

    for (n = 1; n <= 9; n++) {
        term *= (-x * x) / (double)((2 * n) * (2 * n + 1));
        sum += term;
    }
    return sum;
}

double mw_calc_cos(double rad)
{
    double x = wrap_rad(rad);
    double term = 1.0;
    double sum = 1.0;
    int n;

    for (n = 1; n <= 9; n++) {
        term *= (-x * x) / (double)((2 * n - 1) * (2 * n));
        sum += term;
    }
    return sum;
}

double mw_calc_tan(double rad, bool *ok)
{
    double c = mw_calc_cos(rad);
    if (c > -1e-7 && c < 1e-7) {
        if (ok != NULL) *ok = false;
        return 0.0;
    }
    if (ok != NULL) *ok = true;
    return mw_calc_sin(rad) / c;
}

double mw_calc_ln(double x, bool *ok)
{
    double y;
    double y2;
    double term;
    double sum = 0.0;
    int k = 0;
    int n;

    if (x <= 0.0) {
        if (ok != NULL) *ok = false;
        return 0.0;
    }
    if (ok != NULL) *ok = true;
    while (x > 2.0) {
        x *= 0.5;
        k++;
    }
    while (x < 0.5) {
        x *= 2.0;
        k--;
    }
    y = (x - 1.0) / (x + 1.0);
    y2 = y * y;
    term = y;
    for (n = 1; n <= 19; n += 2) {
        sum += term / (double)n;
        term *= y2;
    }
    return 2.0 * sum + (double)k * 0.6931471805599453;
}

double mw_calc_log10(double x, bool *ok)
{
    double l = mw_calc_ln(x, ok);
    if (ok != NULL && !*ok)
        return 0.0;
    return l / 2.3025850929940459;
}
