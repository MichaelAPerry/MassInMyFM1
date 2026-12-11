/* SPDX-License-Identifier: MIT */
/* Host tool: dump the firmware calendar (app/calendar.c) for 2026-01-01..2030-12-31.
 * One line per day and per choice:
 *   YYYY-MM-DD<TAB>choice<TAB>choices<TAB>weekday(0=Mon)<TAB>sundayCycle<TAB>weekdayCycle<TAB>season<TAB>rank<TAB>name
 * Build: cc -std=c99 -Wall -Wextra -I app tools/lectionary/calendar_dump.c app/calendar.c -o <out> */
#include <stdio.h>
#include "calendar.h"

int main(void)
{
    for (int y = 2026; y <= 2030; ++y)
        for (int m = 1; m <= 12; ++m)
            for (int d = 1; d <= missa_days_in_month(y, m); ++d) {
                unsigned n = missa_calendar_choices(y, m, d);
                for (unsigned c = 0; c < n; ++c) {
                    missa_observance o = missa_calendar_choice(y, m, d, c, false);
                    printf("%04d-%02d-%02d\t%u\t%u\t%u\t%c\t%s\t%s\t%s\t%s\n", y, m, d, c, n,
                           missa_calendar_weekday(y, m, d), o.sunday_cycle, o.weekday_cycle,
                           o.season ? o.season : "-", o.rank, o.name);
                }
            }
    return 0;
}
