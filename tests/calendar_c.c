/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../app/calendar.h"

int main(void)
{
    int year, month, day, thursday;
    char expected[100];
    unsigned cases = 0;
    while (scanf("%d %d %d %d %99[^\n]", &year, &month, &day, &thursday, expected) == 5) {
        missa_observance o = missa_calendar(year, month, day, thursday, false);
        if (strcmp(o.name, expected) != 0) {
            fprintf(stderr, "%04d-%02d-%02d (%s Ascension): expected %s, got %s\n",
                    year, month, day, thursday ? "Thursday" : "Sunday", expected, o.name);
            return 1;
        }
        if (strcmp(expected, "Ascension of the Lord") == 0)
            assert(strcmp(missa_calendar(year, month, day, !thursday, false).name, expected) != 0);
        ++cases;
    }
    assert(feof(stdin) && cases == 42);

    assert(missa_days_in_month(1900, 2) == 28);
    assert(missa_days_in_month(2000, 2) == 29);
    assert(missa_days_in_month(2199, 12) == 31);
    missa_observance o = missa_calendar(2026, 11, 28, false, false);
    assert(o.sunday_cycle == 'A' && strcmp(o.weekday_cycle, "II") == 0);
    o = missa_calendar(2026, 11, 29, false, false);
    assert(o.sunday_cycle == 'B' && strcmp(o.weekday_cycle, "II") == 0);
    o = missa_calendar(2027, 1, 1, false, false);
    assert(o.sunday_cycle == 'B' && strcmp(o.weekday_cycle, "I") == 0);

    assert(missa_calendar(2026, 2, 18, false, false).color == MISSA_VIOLET);
    assert(missa_calendar(2026, 4, 5, false, false).color == MISSA_WHITE);
    assert(missa_calendar(2026, 4, 3, false, false).color == MISSA_RED);
    assert(missa_calendar(2026, 11, 3, false, false).color == MISSA_GREEN);
    assert(missa_calendar(2026, 12, 13, false, false).color == MISSA_ROSE);
    assert(missa_calendar(2026, 3, 15, false, false).color == MISSA_ROSE);
    assert(missa_calendar(2026, 11, 2, false, false).color == MISSA_VIOLET);
    assert(missa_calendar(2026, 11, 2, false, true).color == MISSA_BLACK);
    assert(missa_calendar(2026, 11, 3, false, true).color == MISSA_GREEN);
    assert(strcmp(missa_calendar(2024, 1, 8, false, false).season, "Christmas") == 0);
    assert(strcmp(missa_calendar(2024, 1, 9, false, false).season, "Ordinary Time") == 0);
    assert(strcmp(missa_calendar(2027, 3, 25, false, false).rank, "Triduum") == 0);
    printf("Calendar C: %u USCCB dates, both Ascension rules, cycles, colours and boundaries passed\n", cases);
}
