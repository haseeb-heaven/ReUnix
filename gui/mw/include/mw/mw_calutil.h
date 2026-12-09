/* ReUnix project code; not part of original Research Unix V7. */

#ifndef MW_CALUTIL_H
#define MW_CALUTIL_H

#include <stdbool.h>

bool mw_cal_is_leap(int year);
int mw_cal_days_in_month(int year, int month);
/* Returns 0=Sunday .. 6=Saturday for year>=1752, month=1..12, day=1..31. */
int mw_cal_weekday(int year, int month, int day);
const char *mw_cal_month_name(int month);
void mw_cal_prev_month(int *year, int *month);
void mw_cal_next_month(int *year, int *month);

#endif
