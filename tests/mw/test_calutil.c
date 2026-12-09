/* ReUnix project code; not part of original Research Unix V7. */

#include <stdio.h>
#include <string.h>

#include "mw/mw_calutil.h"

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
    int year = 2026;
    int month = 1;

    check("2000 leap", mw_cal_is_leap(2000));
    check("1900 not leap", !mw_cal_is_leap(1900));
    check("2024 leap", mw_cal_is_leap(2024));
    check("2026 not leap", !mw_cal_is_leap(2026));

    check("Feb 2024 == 29", mw_cal_days_in_month(2024, 2) == 29);
    check("Feb 2026 == 28", mw_cal_days_in_month(2026, 2) == 28);
    check("Dec 2026 == 31", mw_cal_days_in_month(2026, 12) == 31);

    /* 2026-12-09 is Wednesday (3). */
    check("2026-12-09 Wednesday", mw_cal_weekday(2026, 12, 9) == 3);
    check("month name Dec", strcmp(mw_cal_month_name(12), "December") == 0);

    mw_cal_prev_month(&year, &month);
    check("prev from Jan 2026 -> Dec 2025", year == 2025 && month == 12);
    mw_cal_next_month(&year, &month);
    check("next from Dec 2025 -> Jan 2026", year == 2026 && month == 1);

    return failures == 0 ? 0 : 1;
}
