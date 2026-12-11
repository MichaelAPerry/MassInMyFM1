/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdbool.h>

typedef enum {
    MISSA_VIOLET, MISSA_WHITE, MISSA_RED, MISSA_GREEN, MISSA_ROSE, MISSA_BLACK,
    MISSA_COLOR_COUNT
} missa_color;

typedef struct {
    const char *name, *rank, *season;
    missa_color color;
    char sunday_cycle;
    const char *weekday_cycle;
} missa_observance;

/* Gregorian calendar, valid civil dates. Sunday Ascension is the U.S. default.
 * Black is an optional U.S. color for All Souls. Rose is optional on Gaudete
 * and Laetare Sundays and is the display default for those days. */
int missa_days_in_month(int year, int month);
void missa_cycles(int year, int month, int day, char *sunday, const char **weekday);
missa_observance missa_calendar(int year, int month, int day,
                               bool ascension_thursday, bool all_souls_black);

unsigned missa_calendar_weekday(int year, int month, int day);
unsigned missa_calendar_choices(int year, int month, int day);
missa_observance missa_calendar_choice(int year, int month, int day,
                                      unsigned choice, bool all_souls_black);
