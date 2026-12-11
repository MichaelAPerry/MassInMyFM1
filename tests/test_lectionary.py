# SPDX-License-Identifier: MIT
"""Validate data/lectionary (references.json/.tsv, gospels-dr/, crosscheck.tsv).

Run: python3 -m unittest tests.test_lectionary   (or python3 -m unittest discover -s tests)
The calendar test compiles tools/lectionary/calendar_dump.c and needs a C compiler; it is skipped without one.
"""
import datetime
import json
import os
import re
import shutil
import sys
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools", "lectionary"))
import lectionary_lib as L  # noqa: E402

DATA = os.path.join(ROOT, "data", "lectionary")
GOSPELS = os.path.join(DATA, "gospels-dr")
DOC = json.load(open(os.path.join(DATA, "references.json"), encoding="utf-8"))
E = DOC["entries"]
DAYS = ["Mon", "Tue", "Wed", "Thu", "Fri", "Sat"]


def keys_expected():
    """Every key the firmware calendar can need, built independently of the builder."""
    k = set()
    for c in "ABC":
        for n in range(1, 5):
            k.add("ADV%d:%s" % (n, c))
        for n in range(1, 6):
            k.add("LENT%d:%s" % (n, c))
        for n in range(2, 8):
            k.add("EASTER%d:%s" % (n, c))
        for n in range(2, 35):
            k.add("OT%d:%s" % (n, c))
        for base in ("PALM", "PALM.procession", "ASCENSION", "PENTECOST", "TRINITY", "CORPUS", "SACREDHEART",
                     "HOLYFAMILY", "BAPTISM", "EASTERVIGIL", "S614"):
            k.add("%s:%s" % (base, c))
    k |= {"NATIVITY", "NATIVITY.vigil", "NATIVITY.night", "NATIVITY.dawn", "EASTER", "EPIPHANY", "MARYMOTHER",
          "HOLYTHURS", "GOODFRI", "PENTECOST.vigil"}
    for d in DAYS:
        for w in range(1, 4):
            if (w, d) != (3, "Sat"):      # 3rd-week Saturday is always Dec 17-23 (keyed by date)
                k.add("ADV%d.%s" % (w, d))
        for w in range(1, 6):
            k.add("LENT%d.%s" % (w, d))
        for w in range(2, 8):
            k.add("EASTER%d.%s" % (w, d))
        k.add("EASTEROCT.%s" % d)
        k.add("EPI.%s" % d)
        for w in range(1, 35):
            for yr in ("I", "II"):
                k.add("OT%d.%s:%s" % (w, d, yr))
    for d in ("Thu", "Fri", "Sat", "Wed"):
        k.add("ASH.%s" % d)
    for d in ("Mon", "Tue", "Wed"):
        k.add("HOLYWEEK.%s" % d)
    for d in range(17, 25):
        k.add("DEC%d" % d)
    for d in (29, 30, 31):
        k.add("DEC%d" % d)
    for d in range(2, 8):
        k.add("JAN%02d" % d)
    return k


class ReferencesTests(unittest.TestCase):
    def test_every_expected_key_present(self):
        missing = sorted(keys_expected() - set(E))
        self.assertEqual(missing, [])

    def test_solemnities_and_feasts_present(self):
        # solemnities, feasts and memorials with proper readings used by the firmware names
        names = DOC["names"]
        for name, key in names.items():
            if key in ("PALM", "EASTERVIGIL"):
                key += ":A"
            elif key not in E and key + ":A" in E:
                key += ":A"
            self.assertIn(key, E, "firmware name %r -> %r" % (name, key))
        for key in DOC["optional"].values():
            self.assertIn(key, E)
        for key in DOC["vigil"].values():
            self.assertIn(key, E)

    def test_entries_have_number_and_gospel(self):
        for key, e in E.items():
            self.assertIn("n", e, key)
            if key.startswith(("S510", "S572A")) or key in ("S668",):
                continue
            self.assertTrue(e.get("g") or e.get("r1"), key)
        for key, e in E.items():
            if re.match(r"^(ADV|LENT|EASTER|OT)\d+:[ABC]$", key):
                for f in ("r1", "ps", "g"):
                    self.assertTrue(e.get(f), (key, f))
        for key in E:
            if re.match(r"^OT\d+\.\w+:I+$", key):
                for f in ("r1", "ps", "g"):
                    self.assertTrue(E[key].get(f), (key, f))

    def test_references_parse(self):
        bad = []
        for key, e in E.items():
            for f in ("r1", "r2", "g", "gl", "ga", "alt_r1", "alt_r2", "alt_g"):
                v = e.get(f)
                if not v:
                    continue
                for part in re.split(r";\s+(?=[1-3]? ?[A-Z][a-z])", re.sub(r"\s*\(.*?\)", "", v)):
                    if part and not L.ref_is_valid(part.strip(" ;")):
                        bad.append((key, f, part))
        self.assertEqual(bad, [])

    def test_short_abbreviations(self):
        allowed = set(L.BOOKS.values()) | {"Song", "Est", "Eccl"}
        bad = []
        for key, e in E.items():
            for f in ("r1", "r2", "g", "ps", "al"):
                v = e.get(f, "")
                for alt in re.split(r" or |; ", v):
                    m = re.match(r"^((?:[123] )?[A-Za-z]+) \d", alt.strip())
                    if m and m.group(1) not in allowed:
                        bad.append((key, f, alt))
        self.assertEqual(bad, [])

    def test_lectionary_numbers_sane(self):
        for key, e in E.items():
            n = re.match(r"^\d+", str(e["n"]))
            self.assertTrue(n, key)
            self.assertTrue(1 <= int(n.group(0)) <= 1000, key)
        # weekdays: the same number for years I and II
        for w in range(1, 35):
            for d in DAYS:
                self.assertEqual(E["OT%d.%s:I" % (w, d)]["n"], E["OT%d.%s:II" % (w, d)]["n"])
                self.assertEqual(E["OT%d.%s:I" % (w, d)]["g"], E["OT%d.%s:II" % (w, d)]["g"])

    def test_known_values(self):
        self.assertEqual(E["ADV1:A"]["r1"], "Is 2:1-5")
        self.assertEqual(E["ADV1:A"]["ps"], "Ps 122")
        self.assertEqual(E["ADV1:A"]["r2"], "Rom 13:11-14")
        self.assertEqual(E["ADV1:A"]["g"], "Mt 24:37-44")
        self.assertEqual(E["ADV3:B"]["g"], "Jn 1:6-8, 19-28")
        self.assertEqual(E["ADV2:C"]["g"], "Lk 3:1-6")
        self.assertEqual(E["OT3:A"]["g"], "Mt 4:12-17")      # short form
        self.assertEqual(E["OT3:A"]["gl"], "Mt 4:12-23")
        self.assertEqual(E["OT1.Mon:I"]["r1"], "Heb 1:1-6")
        self.assertEqual(E["OT1.Mon:II"]["r1"], "1 Sm 1:1-8")
        self.assertEqual(E["OT1.Mon:I"]["g"], "Mk 1:14-20")
        self.assertEqual(E["S524"]["g"], "Lk 2:22-32")        # Presentation, short form
        self.assertEqual(E["S667"]["g"], "Mt 5:1-12a")
        self.assertEqual(E["S689"]["g"], "Lk 1:26-38")
        self.assertEqual(E["OT34:A"]["g"], "Mt 25:31-46")
        self.assertEqual(str(E["OT34:C"]["n"]), "162")

    def test_tsv_matches_json(self):
        rows = [l.rstrip("\n").split("\t") for l in open(os.path.join(DATA, "references.tsv"), encoding="utf-8")
                if not l.startswith("#")]
        self.assertEqual(len(rows), len(E))
        for r in rows:
            e = E[r[0]]
            self.assertEqual(r[1], str(e["n"]))
            self.assertEqual(r[2], e.get("r1", ""))
            self.assertEqual(r[6], e.get("g", ""))


class GospelTests(unittest.TestCase):
    def files(self):
        return sorted(f for f in os.listdir(GOSPELS) if f.endswith(".txt"))

    def test_files_exist_and_non_empty(self):
        want = set()
        for key, e in E.items():
            for f in ("gf", "alt_gf"):
                if e.get(f):
                    want.add(e[f] + ".txt")
        self.assertEqual(want, set(self.files()))
        self.assertGreaterEqual(len(want), 190)
        for f in want:
            text = open(os.path.join(GOSPELS, f), encoding="utf-8").read()
            body = [l for l in text.split("\n") if l and not l.startswith("#")]
            self.assertTrue(body, f)
            self.assertGreater(sum(len(l) for l in body), 60, f)

    def test_every_sunday_has_gospel_text(self):
        for key, e in E.items():
            if re.match(r"^(ADV|LENT|EASTER|OT)\d+:[ABC]$", key) or key.startswith(("PALM:", "ASCENSION:", "PENTECOST:",
                                                                                     "TRINITY:", "CORPUS:")):
                self.assertTrue(e.get("gf"), key)
                self.assertTrue(os.path.exists(os.path.join(GOSPELS, e["gf"] + ".txt")), key)
        for key in ("NATIVITY", "NATIVITY.vigil", "NATIVITY.night", "NATIVITY.dawn", "EASTER", "EPIPHANY",
                    "MARYMOTHER", "S545", "S543", "S587", "S591", "S622", "S667", "S689", "S524", "S638", "S671"):
            self.assertTrue(E[key].get("gf"), key)

    def test_verse_ranges(self):
        for key, e in E.items():
            for f, gf in (("g", "gf"), ("alt_g", "alt_gf")):
                if not e.get(gf):
                    continue
                ref = e[f]
                text = open(os.path.join(GOSPELS, e[gf] + ".txt"), encoding="utf-8").read().split("\n")
                self.assertTrue(text[0].startswith("# " + ref + " "), (e[gf], text[0], ref))
                nums = [l.split(" ", 1)[0] for l in text if l and not l.startswith("#")]
                spans = L.parse_spec(ref.split(" ", 1)[1])
                self.assertEqual(int(nums[0].split("-")[0].split(":")[-1]), spans[0][0][1], (e[gf], ref))
                self.assertEqual(int(nums[-1].split("-")[-1].split(":")[-1]), spans[-1][1][1], (e[gf], ref))

    def test_text_is_douay_style(self):
        for f in self.files():
            text = open(os.path.join(GOSPELS, f), encoding="utf-8").read()
            self.assertNotIn("\r", text)
            self.assertNotRegex(text, r"[^\x09\x0a\x20-\x7e‘’“”—–]", f)
        # sample Douay wording that differs from NABRE
        t = open(os.path.join(GOSPELS, "L001.txt"), encoding="utf-8").read()
        self.assertIn("Son of man", t)

    def test_short_forms_marked(self):
        for key, e in E.items():
            if e.get("gf") and e.get("gl"):
                head = open(os.path.join(GOSPELS, e["gf"] + ".txt"), encoding="utf-8").read().split("\n")[:4]
                self.assertTrue(any(h.startswith("# SHORT FORM") for h in head), (key, e["gf"]))

    def test_size_budget(self):
        import zlib
        refs = open(os.path.join(DATA, "references.tsv"), "rb").read()
        gos = b"".join(open(os.path.join(GOSPELS, f), "rb").read() for f in self.files())
        total = len(zlib.compress(refs + gos, 9))
        self.assertLess(total, 200 * 1024, "compressed lectionary data exceeds the 200 KB budget")


@unittest.skipUnless(shutil.which("cc"), "needs a C compiler")
class CalendarTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        import crosscheck
        cls.rows, cls.out, cls.gaps, cls.mism, cls.entries = crosscheck.run(ROOT, write=False, verbose=False)

    def test_every_day_resolves(self):
        self.assertEqual(self.gaps, [])
        days = {o[0] for o in self.out}
        d = datetime.date(2026, 1, 1)
        want = set()
        while d <= datetime.date(2030, 12, 31):
            want.add(d.isoformat())
            d += datetime.timedelta(1)
        self.assertEqual(days, want)
        for o in self.out:
            self.assertIn(o[5], self.entries, o)

    def test_week_arithmetic_matches_firmware_names(self):
        self.assertEqual(self.mism, [])

    def test_committed_crosscheck_is_current(self):
        path = os.path.join(DATA, "crosscheck.tsv")
        lines = [l.rstrip("\n") for l in open(path, encoding="utf-8") if not l.startswith("#")]
        fresh = ["\t".join(str(x) for x in o) for o in self.out]
        self.assertEqual(lines, fresh)

    def test_spot_checks(self):
        got = {(o[0], o[1]): o[5] for o in self.out}
        self.assertEqual(got[("2026-11-29", 0)], "ADV1:B")
        self.assertEqual(got[("2026-12-25", 0)], "NATIVITY")
        self.assertEqual(got[("2027-03-28", 0)], "EASTER")
        self.assertEqual(got[("2026-05-24", 0)], "PENTECOST:A")
        self.assertEqual(got[("2026-06-23", 0)][:4], "OT12")


if __name__ == "__main__":
    unittest.main()
