/* ReUnix project code; not part of original Research Unix V7. */

#ifndef MW_CALCUTIL_H
#define MW_CALCUTIL_H

#include <stdbool.h>

/* Evaluate an arithmetic expression (+, -, *, /, parentheses, decimals).
 * Returns true on success and formats result into out_buf. */
bool mw_calc_eval(const char *expr, double *out_val, char *err_buf, int err_cap);
void mw_calc_format(double val, char *out_buf, int out_cap);

#endif
