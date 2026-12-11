# SPDX-License-Identifier: MIT
"""Map a firmware calendar day (app/calendar.c, 2026-2030) to a key in references.json.

The firmware returns, for each date and choice, a name, a rank, a season and the Sunday/weekday cycles.
It does not return the week number, so the weekday position is derived here from date arithmetic and
cross-checked against the week named in the firmware's own weekday strings
("Monday of the 12th Week of Ordinary Time").

Key scheme (see SOURCES.md):
  Sundays/solemnities with cycles   ADV1:A  LENT3:B  EASTER5:C  OT12:A  ASCENSION:B  S614:C  PALM:A
  Cycle-independent days            NATIVITY  EASTER  EPIPHANY  MARYMOTHER  HOLYTHURS  S524  S667
  Weekdays                          ADV2.Tue  DEC21  JAN03  EPI.Wed  ASH.Fri  LENT4.Thu  HOLYWEEK.Mon
                                    EASTEROCT.Tue  EASTER6.Fri  OT12.Mon:II
"""
import datetime
import re
import subprocess

from firmware_names import NAME_KEYS, OPTIONAL_KEYS

ORD = {"First": 1, "Second": 2, "Third": 3, "Fourth": 4, "Fifth": 5, "Sixth": 6, "Seventh": 7}
TD = datetime.timedelta
WD = ["Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"]


def load_dump(path):
    rows = []
    for line in open(path, encoding="utf-8"):
        f = line.rstrip("\n").split("\t")
        rows.append({"date": datetime.date.fromisoformat(f[0]), "choice": int(f[1]), "choices": int(f[2]),
                     "wd": int(f[3]), "sunday_cycle": f[4], "weekday_cycle": f[5], "season": f[6],
                     "rank": f[7], "name": f[8]})
    return rows


def build_dump(src_root, out_exe, out_tsv):
    subprocess.run(["cc", "-std=c99", "-Wall", "-Wextra", "-I", src_root + "/app",
                    src_root + "/tools/lectionary/calendar_dump.c", src_root + "/app/calendar.c",
                    "-o", out_exe], check=True)
    with open(out_tsv, "w", encoding="utf-8") as fh:
        subprocess.run([out_exe], stdout=fh, check=True)


class Anchors:
    """Dates of the movable days of every year, read from the firmware's own output."""

    def __init__(self, rows):
        self.by_year = {}
        for r in rows:
            y = r["date"].year
            a = self.by_year.setdefault(y, {})
            n = r["name"]
            for key, name in (("easter", "Easter Sunday"), ("ash", "Ash Wednesday"), ("palm", None),
                              ("pentecost", "Pentecost Sunday"), ("epiphany", "Epiphany of the Lord"),
                              ("baptism", "Baptism of the Lord"), ("advent", "First Sunday of Advent"),
                              ("christking", "Christ the King")):
                if name and n == name and r["choice"] == 0:
                    a[key] = r["date"]
            if n.startswith("Palm Sunday"):
                a["palm"] = r["date"]


def ordinal_week(wk_text):
    return int(re.match(r"(\d+)", wk_text).group(1))


def weekday_key(d, rows_by_date, anch, weekday_cycle):
    """Key of the plain weekday readings of date d (no saint). Returns (key, how) or (None, why)."""
    y = d.year
    a = anch.by_year[y]
    wd = WD[d.weekday()]
    easter, ash, pent = a["easter"], a["ash"], a["pentecost"]
    advent = a["advent"]
    ck = a["christking"]
    epi, bap = a["epiphany"], a["baptism"]
    if wd == "Sun":
        return None, "sunday"
    if d >= advent:
        if d.month == 12 and d.day >= 26:
            if d.day in (29, 30, 31):
                return "DEC%d" % d.day, "christmas date"
            return None, "christmas feast"
        if d.month == 12 and 17 <= d.day <= 24:
            return "DEC%d" % d.day, "advent date"
        wk = 1 + (d - advent).days // 7
        return "ADV%d.%s" % (wk, wd), "advent"
    if d <= bap:
        if d < epi:
            return "JAN%02d" % d.day, "christmas date"
        return "EPI.%s" % wd, "after epiphany"
    if ash < d < easter - TD(7):
        if d < ash + TD(4):
            return "ASH.%s" % wd, "after ash"
        wk = 1 + (d - (ash + TD(4))).days // 7
        return "LENT%d.%s" % (wk, wd), "lent"
    if easter - TD(7) < d < easter - TD(3):
        return "HOLYWEEK.%s" % wd, "holy week"
    if easter < d <= easter + TD(6):
        return "EASTEROCT.%s" % wd, "octave"
    if easter + TD(6) < d < pent:
        wk = 1 + (d - easter).days // 7
        return "EASTER%d.%s" % (wk, wd), "easter"
    if bap < d < ash:
        wk = 1 + (d - bap).days // 7
    else:  # after Pentecost
        n = -((-(ck - d).days) // 7)  # ceil((ck - d) / 7)
        wk = 34 - n
    return "OT%d.%s:%s" % (wk, wd, weekday_cycle), "ordinary"


def sunday_key(r):
    name = r["name"]
    cyc = r["sunday_cycle"]
    m = re.match(r"^(\d+)(?:st|nd|rd|th) Sunday of Ordinary Time$", name)
    if m:
        return "OT%d:%s" % (int(m.group(1)), cyc)
    m = re.match(r"^(First|Second|Third|Fourth|Fifth|Sixth|Seventh) Sunday of (Advent|Lent|Easter)", name)
    if m:
        return "%s%d:%s" % ({"Advent": "ADV", "Lent": "LENT", "Easter": "EASTER"}[m.group(2)], ORD[m.group(1)], cyc)
    return None


def resolve(r, rows_by_date, anch, entries):
    """-> (primary_key, alt_key_or_empty, note). primary_key is None if the day cannot be resolved."""
    name, rank, d = r["name"], r["rank"], r["date"]
    cyc = r["sunday_cycle"]
    key = sunday_key(r)
    if key is None and name in NAME_KEYS:
        key = NAME_KEYS[name]
    if key is not None:
        if key == "PALM":
            key = "PALM:%s" % cyc
        elif key == "EASTERVIGIL":
            key = "EASTERVIGIL:%s" % cyc
        if key not in entries and "%s:%s" % (key, cyc) in entries:
            key = "%s:%s" % (key, cyc)
        if key not in entries:
            return None, "", "key %s missing from references" % key
        if rank in ("Memorial", "Optional Memorial", "Commemoration") and key.startswith("S") \
                and name != "Commemoration of All the Faithful Departed":
            # Memorials: the saint's own readings only where the Lectionary makes them proper.
            wk, _ = weekday_key(d, rows_by_date, anch, r["weekday_cycle"])
            if rank != "Commemoration" and entries[key].get("use") == "proper":
                return key, wk or "", "memorial with proper readings"
            return wk, key, "memorial: weekday readings (saint's listed readings in alt)"
        return key, "", ""
    if name in OPTIONAL_KEYS:
        wk, _ = weekday_key(d, rows_by_date, anch, r["weekday_cycle"])
        return wk, OPTIONAL_KEYS[name], "optional memorial: weekday readings (own readings in alt)"
    if rank in ("Sunday", "Solemnity", "Feast", "Triduum"):
        return None, "", "unresolved %s" % rank
    # Everything else (weekdays, optional memorials, commemorations, memorials without own readings,
    # U.S. observances, days of prayer) uses the weekday readings of that date.
    wk, how = weekday_key(d, rows_by_date, anch, r["weekday_cycle"])
    if wk is None:
        return None, "", how
    if rank in ("Memorial", "Optional Memorial", "Commemoration", "U.S. Observance", "Day of Prayer"):
        note = "%s: weekday readings" % rank.lower()
    else:
        note = ""
    return wk, "", note
