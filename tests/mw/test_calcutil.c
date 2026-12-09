/* ReUnix project code; not part of original Research Unix V7. */

#include <stdio.h>
#include <string.h>

#include "mw/mw_calcutil.h"

static int failures;

static void check(const char *label, int cond)
{
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", label);
        failures++;
    }
}

int main(void)
{
    double val = 0.0;
    char err[32];
    char out[32];

    check("precedence 2+3*4", mw_calc_eval("2 + 3 * 4", &val, err, sizeof(err)) && val == 14.0);
    mw_calc_format(val, out, sizeof(out));
    check("format 14", strcmp(out, "14") == 0);

    check("parens (2+3)*4", mw_calc_eval("(2 + 3) * 4", &val, err, sizeof(err)) && val == 20.0);
    check("unary -5+8", mw_calc_eval("-5 + 8", &val, err, sizeof(err)) && val == 3.0);
    check("div 7/2", mw_calc_eval("7 / 2", &val, err, sizeof(err)) && val == 3.5);
    check("div by 0 fails", !mw_calc_eval("5 / 0", &val, err, sizeof(err)) &&
                            strcmp(err, "Div by 0") == 0);
    check("bad paren fails", !mw_calc_eval("(1 + 2", &val, err, sizeof(err)));

    return failures == 0 ? 0 : 1;
}
