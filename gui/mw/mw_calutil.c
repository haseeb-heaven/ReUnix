/* ReUnix project code; not part of original Research Unix V7.
 *
 * Pure-C11 Gregorian calendar math for the desktop Calendar app and
 * terminal `cal` built-in.
 */

#include <stddef.h>

#include "mw/mw_calutil.h"

bool mw_cal_is_leap(int year)
{
    if (year % 4 != 0)
        return false;
    if (year % 100 != 0)
        return true;
    return (year % 400) == 0;
}

int mw_cal_days_in_month(int year, int month)
{
    static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (month < 1 || month > 12)
        return 0;
    if (month == 2 && mw_cal_is_leap(year))
        return 29;
    return days[month - 1];
}

int mw_cal_weekday(int year, int month, int day)
{
    /* Tomohiko Sakamoto's algorithm: 0=Sunday .. 6=Saturday. */
    static const int t[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};

    if (month < 1 || month > 12 || day < 1 || day > 31)
        return 0;
    if (month < 3)
        year -= 1;
    return (year + year / 4 - year / 100 + year / 400 + t[month - 1] + day) % 7;
}

const char *mw_cal_month_name(int month)
{
    static const char *const names[12] = {
        "January", "February", "March", "April", "May", "June",
        "July", "August", "September", "October", "November", "December"
    };

    if (month < 1 || month > 12)
        return "Invalid";
    return names[month - 1];
}

void mw_cal_prev_month(int *year, int *month)
{
    if (year == NULL || month == NULL)
        return;
    (*month)--;
    if (*month < 1) {
        *month = 12;
        (*year)--;
    }
}

void mw_cal_next_month(int *year, int *month)
{
    if (year == NULL || month == NULL)
        return;
    (*month)++;
    if (*month > 12) {
        *month = 1;
        (*year)++;
    }
}
