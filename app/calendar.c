/* SPDX-License-Identifier: MIT */
#include "calendar.h"

static bool calendar_leap(int year)
{
    return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

int missa_days_in_month(int year, int month)
{
    static const unsigned char days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    return days[month - 1] + (month == 2 && calendar_leap(year));
}

/* Days since Gregorian 0001-01-01, a Monday. */
static int calendar_day(int year, int month, int day)
{
    static const unsigned short starts[] = {0,31,59,90,120,151,181,212,243,273,304,334};
    int previous = year - 1;
    return previous * 365 + previous / 4 - previous / 100 + previous / 400
           + starts[month - 1] + (month > 2 && calendar_leap(year)) + day - 1;
}

static bool calendar_sunday(int day) { return day % 7 == 6; }
static int calendar_next_sunday(int day) { return day + (6 - day % 7); }
static int calendar_advent(int year) { return calendar_next_sunday(calendar_day(year, 11, 27)); }

static int calendar_easter(int year)
{
    int a = year % 19, b = year / 100, c = year % 100;
    int d = b / 4, e = b % 4, f = (b + 8) / 25, g = (b - f + 1) / 3;
    int h = (19 * a + b - d - g + 15) % 30, i = c / 4, k = c % 4;
    int l = (32 + 2 * e + 2 * i - h - k) % 7, m = (a + 11 * h + 22 * l) / 451;
    int n = h + l - 7 * m + 114;
    return calendar_day(year, n / 31, n % 31 + 1);
}

void missa_cycles(int year, int month, int day, char *sunday, const char **weekday)
{
    int liturgical_year = year + (calendar_day(year, month, day) >= calendar_advent(year));
    *sunday = "ABC"[(liturgical_year - 1) % 3];
    *weekday = year % 2 == 0 ? "II" : "I";
}

missa_observance missa_calendar(int year, int month, int day,
                               bool ascension_thursday, bool all_souls_black)
{
    int today = calendar_day(year, month, day);
    int easter = calendar_easter(year), ash = easter - 46, palm = easter - 7;
    int pentecost = easter + 49, advent = calendar_advent(year);
    int jan2 = calendar_day(year, 1, 2);
    int epiphany = calendar_next_sunday(jan2);
    int baptism = epiphany + (epiphany - jan2 >= 5 ? 1 : 7);
    int ascension = easter + (ascension_thursday ? 39 : 42);
    int christmas = calendar_day(year, 12, 25);
    int joseph = calendar_day(year, 3, 19);
    int annunciation = calendar_day(year, 3, 25);
    int immaculate = calendar_day(year, 12, 8);

    if (joseph >= palm) joseph = palm - 1;
    else if (calendar_sunday(joseph)) ++joseph;
    if (annunciation >= palm && annunciation <= easter + 7) annunciation = easter + 8;
    else if (calendar_sunday(annunciation)) ++annunciation;
    if (calendar_sunday(immaculate)) ++immaculate;

    missa_observance result = {0};
    result.name = calendar_sunday(today) ? "Sunday" : "Weekday";
    result.rank = result.name;
    missa_cycles(year, month, day, &result.sunday_cycle, &result.weekday_cycle);
    if (today >= christmas || today <= baptism) {
        result.season = "Christmas";
        result.color = MISSA_WHITE;
    } else if (today >= advent) {
        result.season = "Advent";
        result.color = MISSA_VIOLET;
    } else if (today >= ash && today < easter) {
        result.season = "Lent";
        result.color = MISSA_VIOLET;
    } else if (today >= easter && today <= pentecost) {
        result.season = "Easter";
        result.color = MISSA_WHITE;
    } else {
        result.season = "Ordinary Time";
        result.color = MISSA_GREEN;
    }

    const struct {
        int date;
        const char *name, *rank, *season;
        missa_color color;
    } special[] = {
        {easter, "Easter Sunday", "Solemnity", "Easter", MISSA_WHITE},
        {ash, "Ash Wednesday", "Weekday", "Lent", MISSA_VIOLET},
        {palm, "Palm Sunday of the Passion of the Lord", "Sunday", "Lent", MISSA_RED},
        {easter - 3, "Holy Thursday", "Triduum", "Triduum", MISSA_WHITE},
        {easter - 2, "Good Friday", "Triduum", "Triduum", MISSA_RED},
        {easter - 1, "Holy Saturday", "Triduum", "Triduum", MISSA_VIOLET},
        {pentecost, "Pentecost Sunday", "Solemnity", "Easter", MISSA_RED},
        {ascension, "Ascension of the Lord", "Solemnity", "Easter", MISSA_WHITE},
        {easter + 56, "Most Holy Trinity", "Solemnity", "Ordinary Time", MISSA_WHITE},
        {easter + 63, "Corpus Christi", "Solemnity", "Ordinary Time", MISSA_WHITE},
        {advent - 7, "Christ the King", "Solemnity", "Ordinary Time", MISSA_WHITE},
        {advent, "First Sunday of Advent", "Sunday", "Advent", MISSA_VIOLET},
        {advent + 14, "Third Sunday of Advent", "Sunday", "Advent", MISSA_ROSE},
        {easter - 21, "Fourth Sunday of Lent", "Sunday", "Lent", MISSA_ROSE},
        {epiphany, "Epiphany of the Lord", "Solemnity", "Christmas", MISSA_WHITE},
        {baptism, "Baptism of the Lord", "Feast", "Christmas", MISSA_WHITE},
        {annunciation, "Annunciation of the Lord", "Solemnity", 0, MISSA_WHITE},
        {joseph, "Saint Joseph, Spouse of the Blessed Virgin Mary", "Solemnity", 0, MISSA_WHITE},
        {immaculate, "Immaculate Conception", "Solemnity", "Advent", MISSA_WHITE},
        {calendar_day(year, 11, 1), "All Saints", "Solemnity", 0, MISSA_WHITE},
        {calendar_day(year, 11, 2), "Commemoration of All the Faithful Departed",
            "Commemoration", 0, all_souls_black ? MISSA_BLACK : MISSA_VIOLET},
        {christmas, "Nativity of the Lord", "Solemnity", "Christmas", MISSA_WHITE},
    };
    for (unsigned i = 0; i < sizeof special / sizeof *special; ++i) {
        if (today != special[i].date) continue;
        result.name = special[i].name;
        result.rank = special[i].rank;
        result.color = special[i].color;
        if (special[i].season) result.season = special[i].season;
        break;
    }
    return result;
}

#include "us_calendar.h"

unsigned missa_calendar_weekday(int year, int month, int day)
{
    return (unsigned)(calendar_day(year, month, day) % 7);
}

static unsigned us_first(int year, int month, int day)
{
    unsigned count = sizeof us_days / sizeof *us_days;
    if (year < 2026 || year > 2030) return count;
    unsigned key = (unsigned)((year - 2026) * 372 + (month - 1) * 31 + day - 1);
    unsigned first = 0, end = count;
    while (first < end) {
        unsigned mid = first + (end - first) / 2;
        if (us_days[mid].day < key) first = mid + 1;
        else end = mid;
    }
    return first < count && us_days[first].day == key ? first : count;
}

unsigned missa_calendar_choices(int year, int month, int day)
{
    unsigned first = us_first(year, month, day), end = first;
    unsigned count = sizeof us_days / sizeof *us_days;
    while (end < count && us_days[end].day == us_days[first].day) ++end;
    return end == first ? 1 : end - first;
}

missa_observance missa_calendar_choice(int year, int month, int day,
                                      unsigned choice, bool all_souls_black)
{
    static const char *const ranks[] = {"Weekday", "Commemoration", "Optional Memorial",
        "Memorial", "Feast", "Feast", "Solemnity", "Solemnity", "Sunday",
        "Triduum", "U.S. Observance", "Day of Prayer"};
    missa_observance result = missa_calendar(year, month, day, false, all_souls_black);
    unsigned first = us_first(year, month, day);
    if (first == sizeof us_days / sizeof *us_days) return result;
    /* Keep the established labels for major days, including Triduum and rose Sundays. */
    if (!choice && result.name != result.rank) return result;
    unsigned count = missa_calendar_choices(year, month, day);
    unsigned selected = first + choice % count;
    unsigned grade = us_days[selected].grade;
    result.name = us_days[selected].name;
    result.rank = ranks[grade];
    result.color = (missa_color)us_days[selected].color;
    return result;
}
