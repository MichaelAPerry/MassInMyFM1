#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Build data/lectionary/references.json + references.tsv.

Input: the Lectionary for Mass (1998/2002 US edition) tables published by
Felix Just, S.J. at https://catholic-resources.org/Lectionary/ (cached HTML in
--cache). Only citations (book chapter:verse) and Lectionary numbers are read;
no lectionary text is used (NABRE text is copyrighted, citations are facts).

Usage: build_references.py --cache DIR [--fetch] [--out data/lectionary]
"""
import argparse
import json
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from lectionary_lib import (abbreviate, alleluia_short, clean_dashes, norm_ref,  # noqa: E402
                            psalm_short, split_alternatives, strip_noise, table_rows)
from firmware_names import NAME_KEYS, OPTIONAL_KEYS, PAGES, VIGIL_KEYS  # noqa: E402

BASE = "https://catholic-resources.org/Lectionary/"
DAYS = {"Mon": "Mon", "Tues": "Tue", "Wed": "Wed", "Thurs": "Thu", "Fri": "Fri", "Sat": "Sat",
        "Monday": "Mon", "Tuesday": "Tue", "Wednesday": "Wed", "Thursday": "Thu",
        "Friday": "Fri", "Saturday": "Sat"}


def fetch(cache):
    os.makedirs(cache, exist_ok=True)
    for p in PAGES:
        dest = os.path.join(cache, p + ".htm")
        if not os.path.exists(dest):
            subprocess.run(["curl", "-sL", "-m", "90", "-o", dest, BASE + p + ".htm"], check=True)


def gospel(cell):
    """-> dict(g=shipped form, gl=long form (only if a shorter form exists), ga=other gospel)."""
    year_alt = None
    ym = re.search(r"\s*/?\s*or,?\s*/?\s*in\s+Years?\s+([ABC]),?\s*(.*)$", cell)
    if ym:
        year_alt = "%s (Year %s)" % (abbreviate(strip_noise(ym.group(2))), ym.group(1))
        cell = cell[:ym.start()]
    s = strip_noise(cell)
    s = re.sub(r"^(?:opt(?:ional)?\.?:\s*)", "", s, flags=re.I)
    s = re.sub(r"\s*\(#\d+(?:\.\d+)?\)", "", s)
    if not s or s in (".", "x", "_"):
        return {}
    alts = split_alternatives(s)
    book = None
    full = []
    for a in alts:
        a = re.sub(r"\s*\+\s*", ", ", a)
        ab = abbreviate(a)
        m = re.match(r"^((?:[123] )?[A-Za-z]+) \d", ab)
        if m and not re.match(r"^\d", a):
            book = m.group(1)
            full.append((ab, True))
        else:
            full.append(("%s %s" % (book, a) if book else a, False))
    out = {}
    primary = full[0][0]
    lengths = [f for f, has_book in full[1:] if not has_book]
    others = [f for f, has_book in full[1:] if has_book]
    if lengths:
        out["g"] = lengths[-1]
        out["gl"] = primary
    else:
        out["g"] = primary
    if others:
        out["ga"] = " or ".join(others)
    if year_alt:
        out["ga"] = (out["ga"] + " or " if "ga" in out else "") + year_alt
    return out


def reading(cell):
    return norm_ref(cell)


def rec(n, r1="", ps="", r2="", al="", g="", **extra):
    d = {"n": n}
    if r1:
        d["r1"] = reading(r1)
    if ps:
        d["ps"] = psalm_short(ps)
    if r2 and r2 not in ("x", "."):
        v = reading(r2)
        if v:
            d["r2"] = v
    a = alleluia_short(al) if al else ""
    if a:
        d["al"] = a
    d.update(gospel(g))
    for k, v in extra.items():
        if v:
            d[k] = v
    return {k: v for k, v in d.items() if v not in ("", None)}


def ordinal(s):
    m = re.match(r"^(\d+)(?:st|nd|rd|th)\b", s)
    return int(m.group(1)) if m else None


def cycle_of(name):
    m = re.search(r"[-–]\s*([ABC])\b", name)
    return m.group(1) if m else None


def sunday_tables(cache, E, page, season_id):
    for r in table_rows(os.path.join(cache, page + ".htm")):
        if len(r) < 8 or not re.match(r"^\d+$", r[1] or ""):
            continue
        name = r[2]
        n = int(r[1])
        c = cycle_of(name)
        if season_id == "OT":
            num = ordinal(name)
            if not c or num is None or "Baptism" in name:
                continue
            key = "OT%d:%s" % (num, c)
        else:
            m = re.match(r"^(\d+)(?:st|nd|rd|th) Sunday of (Advent|Lent|Easter)", name)
            if not m or not c:
                continue
            key = "%s%d:%s" % ({"Advent": "ADV", "Lent": "LENT", "Easter": "EASTER"}[m.group(2)],
                               int(m.group(1)), c)
        E[key] = rec(n, r[3], r[4], r[5], r[6], r[7])


def split_cycles(cell):
    """'A: x / B: y / C: z' -> {'A': 'x', ...}; None if the cell has no cycle labels."""
    if not re.search(r"\bA:\s", cell):
        return None
    out = {}
    for m in re.finditer(r"([ABC]):\s*(.*?)(?=\s*/?\s*[ABC]:\s|$)", cell):
        out[m.group(1)] = m.group(2).strip(" /")
    return out


def build(cache):
    E = {}
    # ------------------------------------------------------------------ Sundays
    sunday_tables(cache, E, "1998USL-Advent", "ADV")
    sunday_tables(cache, E, "1998USL-Lent", "LENT")
    sunday_tables(cache, E, "1998USL-Easter", "EASTER")
    for p in ("1998USL-OrdinaryA", "1998USL-OrdinaryB", "1998USL-OrdinaryC"):
        sunday_tables(cache, E, p, "OT")

    # Lent: Palm Sunday and Easter Triduum
    lent = table_rows(os.path.join(cache, "1998USL-Lent.htm"))
    for r in lent:
        if len(r) >= 8 and r[1] in ("37", "38"):
            procession = r[1] == "37"
            g = split_cycles(r[7])
            for c in "ABC":
                key = ("PALM.procession:%s" if procession else "PALM:%s") % c
                E[key] = rec(int(r[1]), r[3] if not procession else "", r[4] if not procession else "",
                             r[5] if not procession else "", r[6] if not procession else "", g[c])
    for r in table_rows(os.path.join(cache, "1998USL-Easter.htm")):
        if len(r) < 8 or not re.match(r"^\d+$", r[1] or ""):
            continue
        n = int(r[1])
        if n == 39:
            E["HOLYTHURS"] = rec(39, r[3], r[4], r[5], r[6], r[7])
        elif n == 40:
            E["GOODFRI"] = rec(40, r[3], r[4], r[5], r[6], r[7])
        elif n == 42:
            E["EASTER"] = rec(42, r[3], r[4], r[5], r[6], r[7])
        elif n == 62 and "EASTERVIGIL" not in E and "Vigil Mass" in r[2] and "Extended" not in r[2]:
            E["PENTECOST.vigil"] = rec(62, r[3], r[4], r[5], r[6], r[7])
        elif n == 58 and re.search(r"Ascension", r[2]):
            c = cycle_of(r[2])
            E["ASCENSION:%s" % c] = rec(58, r[3], r[4], r[5], r[6], r[7])
        elif n in (59, 60, 61):
            c = cycle_of(r[2])
            E["EASTER7:%s" % c] = rec(n, r[3], r[4], r[5], r[6], r[7])
        elif n == 63:
            c = cycle_of(r[2]) or "A"
            E["PENTECOST:%s" % c] = rec(63, r[3], r[4], r[5], r[6], r[7])
    # Easter Vigil: seven OT readings (at least three, always Ex 14), epistle, gospel by cycle.
    vig = {"r1": "Gn 1:1-2:2 or 1:1, 26-31a; Gn 22:1-18 or 22:1-2, 9a, 10-13, 15-18; Ex 14:15-15:1; "
                 "Is 54:5-14; Is 55:1-11; Bar 3:9-15, 32-4:4; Ez 36:16-17a, 18-28",
           "ps": "Ps 104 or 33; Ps 16; Ex 15; Ps 30; Is 12; Ps 19; Ps 42-43 or Is 12 or Ps 51",
           "r2": "Rom 6:3-11 (then Ps 118)",
           "note": "Vigil: 3 to 7 OT readings (Ex 14 always), each followed by its psalm"}
    for c, g in (("A", "Matt 28:1-10"), ("B", "Mark 16:1-7"), ("C", "Luke 24:1-12")):
        E["EASTERVIGIL:" + c] = dict({"n": 41}, **vig, **gospel(g))
    # Christmas
    for r in table_rows(os.path.join(cache, "1998USL-Christmas.htm")):
        if len(r) < 8 or not re.match(r"^\d+$", r[1] or ""):
            continue
        n = int(r[1])
        name = r[2]
        if n == 13:
            E["NATIVITY.vigil"] = rec(13, r[3], r[4], r[5], r[6], r[7])
        elif n == 14:
            E["NATIVITY.night"] = rec(14, r[3], r[4], r[5], r[6], r[7])
        elif n == 15:
            E["NATIVITY.dawn"] = rec(15, r[3], r[4], r[5], r[6], r[7])
        elif n == 16:
            E["NATIVITY"] = rec(16, r[3], r[4], r[5], r[6], r[7])
        elif n == 17:
            c = cycle_of(name) or "A"
            E["HOLYFAMILY:%s" % c] = rec(17, r[3], r[4], r[5], r[6], r[7])
        elif n == 18:
            E["MARYMOTHER"] = rec(18, r[3], r[4], r[5], r[6], r[7])
        elif n == 20:
            E["EPIPHANY"] = rec(20, r[3], r[4], r[5], r[6], r[7])
        elif n == 21:
            c = cycle_of(name) or "A"
            E["BAPTISM:%s" % c] = rec(21, r[3], r[4], r[5], r[6], r[7])
    # Optional readings for years B/C of Holy Family, Baptism, Pentecost and Ascension: the Lectionary
    # allows the Year A readings every year. Keep the Year A readings as defaults and the others as alternates.
    for base in ("HOLYFAMILY", "BAPTISM"):
        a = E["%s:A" % base]
        for c in "BC":
            e = E["%s:%s" % (base, c)]
            for f in ("r1", "ps", "r2"):
                if a.get(f) and e.get(f) and e[f] != a[f]:
                    e["alt_" + f] = e[f]
                if a.get(f):
                    e[f] = a[f]
    pa = E["PENTECOST:A"]
    for c in "BC":
        e = E["PENTECOST:%s" % c]
        for f in ("r2", "g"):
            if pa.get(f) and e.get(f) and e[f] != pa[f]:
                e["alt_" + f] = e[f]
            if pa.get(f):
                e[f] = pa[f]
        e.pop("al", None) if not e.get("al") else None
    # Ascension: second reading B/C are optional (Eph 4 / Heb 9); gospel is per cycle.
    for c in "BC":
        e = E["ASCENSION:%s" % c]
        a = E["ASCENSION:A"]
        if e.get("r2") and e["r2"] != a["r2"]:
            e["alt_r2"] = e["r2"]
            e["r2"] = a["r2"]

    # Solemnities of the Lord in OT
    for r in table_rows(os.path.join(cache, "1998USL-Solemnities.htm")):
        if len(r) < 8 or not re.match(r"^\d+$", r[1] or ""):
            continue
        n = int(r[1])
        m = {164: ("TRINITY", "A"), 165: ("TRINITY", "B"), 166: ("TRINITY", "C"),
             167: ("CORPUS", "A"), 168: ("CORPUS", "B"), 169: ("CORPUS", "C"),
             170: ("SACREDHEART", "A"), 171: ("SACREDHEART", "B"), 172: ("SACREDHEART", "C")}
        if n in m:
            E["%s:%s" % m[n]] = rec(n, r[3], r[4], r[5], r[6], r[7])
    # All Souls (Lectionary 668): the Lectionary offers a list of options for every reading.
    for r in table_rows(os.path.join(cache, "1998USL-Solemnities.htm")):
        if len(r) >= 8 and r[0] == "668":
            e = rec(668, r[3], r[4], r[5], "", r[6])
            e.update({"name": "All Souls", "kind": "solemnity", "use": "proper",
                      "note": "several options per reading; first listed shown"})
            E["S668"] = e
    # Triduum extras
    E["HOLYWEEK.chrism"] = rec(260, "Isa 61:1-3a, 6a, 8b-9", "Ps 89", "Rev 1:5-8", "Isa 61:1", "Luke 4:16-21")

    # ------------------------------------------------------------------ Weekdays
    rows = table_rows(os.path.join(cache, "2002USL-Weekdays-AdventChristmas.htm"))
    for r in rows:
        if len(r) < 6:
            continue
        if re.match(r"^(\[?\d+/\d+\]?|x)$", r[0]) and len(r) >= 7 and re.match(r"^\d+", r[1]):
            n = int(re.match(r"\d+", r[1]).group(0))
            day = r[2]
            m = re.match(r"^(\d)(?:st|nd|rd|th) Week of Advent \u2013 (\w+)", day)
            if m:
                E["ADV%s.%s" % (m.group(1), DAYS[m.group(2)])] = rec(n, r[3].replace("\u2020", ""), r[4], "", r[5], r[6])
                continue
            m = re.match(r"^December (\d+)", day)
            if m:
                E["DEC%02d" % int(m.group(1))] = rec(n, r[3], r[4], "", r[5], r[6])
            continue
        m0 = re.match(r"^(\d+)", r[0])
        if not m0:
            continue
        n = int(m0.group(1))
        day = r[1]
        m = re.match(r"^Dec\. (29|30|31)\b", day)
        if m and n in (202, 203, 204):
            E["DEC%s" % m.group(1)] = rec(n, r[2], r[3], "", r[4], r[5])
            continue
        m = re.match(r"^\[?Jan\. (\d)\]?", day)
        if m and n in (205, 206, 207, 208, 209, 210):
            E["JAN%02d" % int(m.group(1))] = rec(n, r[2], r[3], "", r[4], r[5])
            continue
        m = re.match(r"^(\w+)day after Epiphany", day)
        if m and m.group(1) + "day" in DAYS:
            E["EPI.%s" % DAYS[m.group(1) + "day"]] = rec(n, r[2], r[3], "", r[4], r[5])

    for r in table_rows(os.path.join(cache, "2002USL-Weekdays-Lent.htm")):
        if len(r) < 7 or not re.match(r"^\d+", r[1] or ""):
            continue
        n = int(re.match(r"\d+", r[1]).group(0))
        day = r[2]
        if day == "Ash Wednesday":
            E["ASH.Wed"] = rec(n, "Joel 2:12-18", "Ps 51", "2 Cor 5:20-6:2", r[5], r[6])
            continue
        m = re.match(r"^(\w+)day after Ash Wed", day)
        if m:
            E["ASH.%s" % DAYS[m.group(1) + "day"]] = rec(n, r[3], r[4], "", r[5], r[6])
            continue
        m = re.match(r"^(\d)(?:st|nd|rd|th) Week of Lent – (\w+)", day)
        if m and m.group(2) in DAYS:
            e = rec(n, r[3], r[4], "", r[5], r[6])
            if n == 251:
                e["ga"] = "Jn 8:12-20 (Year C)"
                e["g"] = "Jn 8:1-11"
            E["LENT%s.%s" % (m.group(1), DAYS[m.group(2)])] = e
            continue
        m = re.match(r"^Holy Week – (\w+)$", day)
        if m and m.group(1) in DAYS:
            E["HOLYWEEK.%s" % DAYS[m.group(1)]] = rec(n, r[3], r[4], "", r[5], r[6])

    for r in table_rows(os.path.join(cache, "2002USL-Weekdays-Easter.htm")):
        if len(r) < 7 or not re.match(r"^\d+", r[1] or ""):
            continue
        n = int(re.match(r"\d+", r[1]).group(0))
        day = r[2]
        m = re.match(r"^Octave of Easter - (\w+)", day)
        if m:
            E["EASTEROCT.%s" % DAYS[m.group(1)]] = rec(n, r[3], r[4], "", r[5], r[6])
            continue
        m = re.match(r"^(\d)(?:st|nd|rd|th) Week of Easter - (\w+)", day)
        if m:
            e = rec(n, r[3], r[4], "", r[5], r[6])
            if n == 279:
                e["g"] = "Jn 10:1-10"
                e["ga"] = "Jn 10:11-18 (Year A)"
            E["EASTER%s.%s" % (m.group(1), DAYS[m.group(2)])] = e

    for page, yr in (("2002USL-Weekdays-OT-I", "I"), ("2002USL-Weekdays-OT-II", "II")):
        for r in table_rows(os.path.join(cache, page + ".htm")):
            if len(r) < 6 or not re.match(r"^\d+$", r[0] or ""):
                continue
            m = re.match(r"^Week (\d+) - (\w+)$", r[1])
            if not m:
                continue
            E["OT%s.%s:%s" % (m.group(1), DAYS[m.group(2)], yr)] = rec(int(r[0]), r[2], r[3], "", r[4], r[5])

    # ------------------------------------------------------------------ Sanctoral
    S = {}
    for r in table_rows(os.path.join(cache, "2002USL-Sanctoral.htm")):
        if len(r) < 10 or not re.match(r"^\[?\d+", r[0]):
            continue
        num = r[0].strip("[]")
        if num == "18":
            continue
        rank, commons = r[3], r[4]
        low = rank.lower()
        if "solemnity" in low:
            kind = "solemnity"
        elif "feast" in low:
            kind = "feast"
        elif low.startswith("mem") or "usa mem" in low or "univ. opt" in low and "usa mem" in low:
            kind = "memorial"
        else:
            kind = "optional"
        marked = lambda c: "(#" in c  # noqa: E731
        readings = r[5:10]
        proper_all = kind in ("solemnity", "feast") or "PROPER" in commons
        partial = any(c and not marked(c) and not c.startswith(("x", "(see", ".", "_", "[")) for c in (r[5], r[9]))
        if num == "668":
            continue
        if kind in ("solemnity", "feast") or (kind == "memorial" and (proper_all or partial)) or \
                (kind == "optional" and "PROPER" in commons):
            name = re.sub(r"\s+/\s+", " ", r[2])
            key = "S" + num.replace("/", "-")
            e = rec(num, r[5], r[6], r[7] if r[7] not in ("x",) else "", r[8], r[9])
            e["name"] = name
            e["kind"] = kind
            e["date"] = re.sub(r"\s+/\s+", " ", r[1])
            e["use"] = "proper" if proper_all else "listed"
            mo = re.search(r"PROPER ([A-Za-z &]+?)(?:[:,]|$)", commons.replace(" / ", " "))
            if kind == "memorial" and mo and not commons.startswith("PROPER ("):
                e["note"] = "only the %s is proper; the other readings come from the Commons or the weekday" % \
                    mo.group(1).strip().lower().replace("first reading", "first reading").replace("sequence & gospel", "gospel")
            cyc = split_cycles(r[9])
            if cyc:
                for c in "ABC":
                    ec = dict(e)
                    ec.update(gospel(cyc[c]))
                    S["%s:%s" % (key, c)] = ec
            else:
                S[key] = e
    E.update(S)
    return E


SUNDAY_PREFIX = re.compile(r"^(ADV|LENT|EASTER|OT)\d+:[ABC]$")
SINGLE = {"PALM.procession:A", "PALM.procession:B", "PALM.procession:C", "PALM:A", "PALM:B", "PALM:C",
          "ASCENSION:A", "ASCENSION:B", "ASCENSION:C", "PENTECOST:A", "PENTECOST:B", "PENTECOST:C",
          "PENTECOST.vigil", "TRINITY:A", "TRINITY:B", "TRINITY:C", "CORPUS:A", "CORPUS:B", "CORPUS:C",
          "SACREDHEART:A", "SACREDHEART:B", "SACREDHEART:C", "HOLYFAMILY:A", "HOLYFAMILY:B", "HOLYFAMILY:C",
          "BAPTISM:A", "BAPTISM:B", "BAPTISM:C", "NATIVITY", "NATIVITY.vigil", "NATIVITY.night", "NATIVITY.dawn",
          "EASTER", "EPIPHANY", "MARYMOTHER", "HOLYTHURS", "GOODFRI", "EASTERVIGIL:A", "EASTERVIGIL:B",
          "EASTERVIGIL:C", "S524", "S614:A", "S614:B", "S614:C", "S638", "S671"}


def gospel_targets(E):
    """Entries whose Gospel text is shipped: every Sunday (A/B/C), solemnity, holy day and the feasts that can
    replace a Sunday, plus the Triduum. Returns {key: [(ref, suffix_hint)]}; the Gospel of the Mass of the
    Lectionary number is E[key]['g']; Pentecost B/C also ship their optional Gospel (alt_g)."""
    keys = [k for k in E if SUNDAY_PREFIX.match(k) or k in SINGLE or
            (k.startswith("S") and not k.startswith("SACRED") and E[k].get("kind") == "solemnity")]
    return sorted(set(keys))


def assign_gospel_files(E):
    """Set E[key]['gf'] (and 'alt_gf') = file stem 'L<number>[-<cycle>]'. One file per distinct (number, passage)."""
    files = {}   # (n, ref) -> stem
    by_n = {}
    for k in gospel_targets(E):
        e = E[k]
        n = str(e["n"])
        for fld, gfld in (("g", "gf"), ("alt_g", "alt_gf")):
            ref = e.get(fld)
            if not ref:
                continue
            by_n.setdefault(n, [])
            if (n, ref) not in files:
                files[(n, ref)] = None
                by_n[n].append((ref, k))
    for n, lst in by_n.items():
        for i, (ref, k) in enumerate(lst):
            base = "L%03d" % int(n) if n.isdigit() else "L" + n
            if len(lst) > 1:
                cyc = k.split(":")[1] if ":" in k else str(i)
                suffix = "-" + cyc
                if any(files.get((n, r2)) == base + suffix for r2, _ in lst[:i]):
                    suffix += str(i)
                base += suffix
            files[(n, ref)] = base
    for k in gospel_targets(E):
        e = E[k]
        n = str(e["n"])
        if e.get("g"):
            e["gf"] = files[(n, e["g"])]
        if e.get("alt_g"):
            e["alt_gf"] = files[(n, e["alt_g"])]
    return files


FIELDS = ["r1", "ps", "r2", "al", "g", "gl", "ga", "alt_r1", "alt_ps", "alt_r2", "alt_g", "gf", "alt_gf", "name", "kind", "use", "note"]


def write(E, out):
    os.makedirs(out, exist_ok=True)
    meta = {
        "about": "MISSA lectionary references: US Lectionary for Mass (1998/2002 edition) numbers and citations. "
                 "Citations only; no lectionary text. See SOURCES.md.",
        "cycles": "Sunday cycle A/B/C and weekday year I/II come from the firmware (app/calendar.c).",
        "fields": {"n": "Lectionary number", "r1": "first reading", "ps": "responsorial psalm (chapter)",
                   "r2": "second reading", "al": "gospel acclamation verse reference", "g": "Gospel as shipped in "
                   "gospels-dr (short form when the Lectionary offers one)", "gl": "long form of the Gospel",
                   "ga": "alternate Gospel", "alt_*": "optional alternates (Year B/C Holy Family, Baptism, "
                   "Pentecost, Ascension, optional memorials)", "kind": "solemnity|feast|memorial|optional",
                   "use": "proper = the saint's readings are mandatory on that day; listed = printed in the "
                   "Lectionary but the weekday readings remain the default"},
        "optional_memorials": "Optional memorials and commemorations use the weekday readings.",
    }
    ordered = {k: {f: E[k][f] for f in ["n"] + FIELDS if f in E[k]} for k in sorted(E)}
    doc = {"meta": meta, "entries": ordered, "names": NAME_KEYS, "optional": OPTIONAL_KEYS, "vigil": VIGIL_KEYS}
    with open(os.path.join(out, "references.json"), "w", encoding="utf-8") as fh:
        json.dump(doc, fh, ensure_ascii=False, indent=0, separators=(",", ":"))
        fh.write("\n")
    with open(os.path.join(out, "references.tsv"), "w", encoding="utf-8") as fh:
        fh.write("#key\tn\t" + "\t".join(FIELDS[:7]) + "\n")
        for k in sorted(E):
            e = E[k]
            fh.write(k + "\t" + str(e["n"]) + "\t" + "\t".join(e.get(f, "") for f in FIELDS[:7]) + "\n")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cache", required=True)
    ap.add_argument("--fetch", action="store_true")
    ap.add_argument("--out", default="data/lectionary")
    ap.add_argument("--dump", action="store_true")
    a = ap.parse_args()
    if a.fetch:
        fetch(a.cache)
    E = build(a.cache)
    assign_gospel_files(E)
    if a.dump:
        for k in sorted(E):
            print(k, json.dumps(E[k], ensure_ascii=False))
        return
    write(E, a.out)
    print("%d entries" % len(E))


if __name__ == "__main__":
    main()
