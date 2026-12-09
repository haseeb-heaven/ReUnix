/* ReUnix project code; not part of original Research Unix V7. */

#ifndef MW_CALCUTIL_H
#define MW_CALCUTIL_H

#include <stdbool.h>

#define MW_CALC_PI 3.14159265358979323846

/* Evaluate an arithmetic expression (+, -, *, /, ^, parentheses, decimals).
 * Returns true on success and formats result via mw_calc_format. */
bool mw_calc_eval(const char *expr, double *out_val, char *err_buf, int err_cap);
void mw_calc_format(double val, char *out_buf, int out_cap);

double mw_calc_sqrt(double x, bool *ok);
double mw_calc_sin(double rad);
double mw_calc_cos(double rad);
double mw_calc_tan(double rad, bool *ok);
double mw_calc_ln(double x, bool *ok);
double mw_calc_log10(double x, bool *ok);
double mw_calc_pow_int(double base, int exp);

#endif
