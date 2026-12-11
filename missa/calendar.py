"""Partial, explicitly scoped Roman Rite (U.S.) calendar reference engine.

This module intentionally returns provisional results for weekdays and does not
claim to implement the complete General Roman Calendar or local propers.
"""
from dataclasses import dataclass
from datetime import date, timedelta

@dataclass(frozen=True)
class Observance:
    date: date
    name: str
    rank: str
    season: str
    color: str
    sunday_cycle: str
    weekday_cycle: str
    verified: bool = False

def easter(year: int) -> date:
    """Gregorian computus."""
    a = year % 19
    b, c = divmod(year, 100)
    d, e = divmod(b, 4)
    f = (b + 8) // 25
    g = (b - f + 1) // 3
    h = (19 * a + b - d - g + 15) % 30
    i, k = divmod(c, 4)
    l = (32 + 2 * e + 2 * i - h - k) % 7
    m = (a + 11 * h + 22 * l) // 451
    month, day = divmod(h + l - 7 * m + 114, 31)
    return date(year, month, day + 1)

def advent_start(year: int) -> date:
    # Sunday nearest November 30, between Nov 27 and Dec 3.
    nov27 = date(year, 11, 27)
    return nov27 + timedelta(days=(6 - nov27.weekday()) % 7)

def cycles(d: date) -> tuple[str, str]:
    year = d.year + (d >= advent_start(d.year))
    return "ABC"[(year - 1) % 3], "II" if d.year % 2 == 0 else "I"

def observance(d: date, *, ascension_thursday: bool = False) -> Observance:
    """Return the U.S. reference observance, with Ascension on Sunday by default."""
    e = easter(d.year)
    ash = e - timedelta(days=46)
    palm = e - timedelta(days=7)
    pentecost = e + timedelta(days=49)
    advent = advent_start(d.year)
    jan2 = date(d.year, 1, 2)
    epiphany = jan2 + timedelta(days=(6 - jan2.weekday()) % 7)
    baptism = epiphany + timedelta(days=1 if epiphany.day >= 7 else 7)
    ascension = e + timedelta(days=39 if ascension_thursday else 42)
    joseph = date(d.year, 3, 19)
    if joseph >= palm:
        # Follow the U.S. Holy Week precedent documented in 2008.
        joseph = palm - timedelta(days=1)
    elif joseph.weekday() == 6:
        joseph += timedelta(days=1)
    annunciation = date(d.year, 3, 25)
    if palm <= annunciation <= e + timedelta(days=7):
        annunciation = e + timedelta(days=8)
    elif annunciation.weekday() == 6:
        annunciation += timedelta(days=1)
    immaculate = date(d.year, 12, 8)
    if immaculate.weekday() == 6:
        immaculate += timedelta(days=1)
    if d >= date(d.year, 12, 25) or d <= baptism:
        season, color = "Christmas", "white"
    elif d >= advent:
        season, color = "Advent", "violet"
    elif ash <= d < e:
        season, color = "Lent", "violet"
    elif e <= d <= pentecost:
        season, color = "Easter", "white"
    else:
        season, color = "Ordinary Time", "green"
    special = {
        e: ("Easter Sunday", "solemnity", "white", "Easter"),
        ash: ("Ash Wednesday", "weekday", "violet", "Lent"),
        palm: ("Palm Sunday of the Passion of the Lord", "sunday", "red", "Lent"),
        e - timedelta(days=3): ("Holy Thursday", "triduum", "white", "Triduum"),
        e - timedelta(days=2): ("Good Friday", "triduum", "red", "Triduum"),
        e - timedelta(days=1): ("Holy Saturday", "triduum", "violet", "Triduum"),
        pentecost: ("Pentecost Sunday", "solemnity", "red", "Easter"),
        ascension: ("Ascension of the Lord", "solemnity", "white", "Easter"),
        e + timedelta(days=56): ("Most Holy Trinity", "solemnity", "white", "Ordinary Time"),
        e + timedelta(days=63): ("Corpus Christi", "solemnity", "white", "Ordinary Time"),
        advent - timedelta(days=7): ("Christ the King", "solemnity", "white", "Ordinary Time"),
        advent: ("First Sunday of Advent", "sunday", "violet", "Advent"),
        advent + timedelta(days=14): ("Third Sunday of Advent", "sunday", "rose", "Advent"),
        e - timedelta(days=21): ("Fourth Sunday of Lent", "sunday", "rose", "Lent"),
        epiphany: ("Epiphany of the Lord", "solemnity", "white", "Christmas"),
        baptism: ("Baptism of the Lord", "feast", "white", "Christmas"),
        annunciation: ("Annunciation of the Lord", "solemnity", "white", season),
        joseph: ("Saint Joseph, Spouse of the Blessed Virgin Mary", "solemnity", "white", season),
        immaculate: ("Immaculate Conception", "solemnity", "white", "Advent"),
        date(d.year, 11, 1): ("All Saints", "solemnity", "white", season),
        date(d.year, 11, 2): ("Commemoration of All the Faithful Departed", "commemoration", "violet", season),
        date(d.year, 12, 25): ("Nativity of the Lord", "solemnity", "white", "Christmas"),
    }
    sunday, weekday = cycles(d)
    if d in special:
        name, rank, color, season = special[d]
        return Observance(d, name, rank, season, color, sunday, weekday)
    if d.weekday() == 6:
        name, rank = "Sunday (provisional; proper unimplemented)", "sunday"
    else:
        name, rank = "Weekday (provisional; memorials unimplemented)", "weekday"
    return Observance(d, name, rank, season, color, sunday, weekday)
