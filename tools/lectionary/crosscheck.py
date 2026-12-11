#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Cross-check references.json against the firmware calendar for 2026-01-01..2030-12-31.

1. Compiles tools/lectionary/calendar_dump.c against app/calendar.c (as tools/preview does) and dumps every
   date and every choice.
2. Resolves each to a references key (lectionary_resolve.py) and reports every gap.
3. Verifies the weekday arithmetic against the weeks named by the firmware itself.
4. Optionally (--usccb DIR) compares the resolved readings with saved USCCB daily-readings pages
   (references and Lectionary numbers only).

Writes data/lectionary/crosscheck.tsv (one line per date and choice) unless --no-write.
"""
import argparse
import collections
import json
import os
import re
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lectionary_resolve as R  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def load_entries(path):
    return json.load(open(path, encoding="utf-8"))["entries"]


def run(root=ROOT, data=None, write=True, verbose=True):
    data = data or os.path.join(root, "data", "lectionary")
    entries = load_entries(os.path.join(data, "references.json"))
    tmp = tempfile.mkdtemp(prefix="missa-lect-")
    exe, tsv = os.path.join(tmp, "calendar_dump"), os.path.join(tmp, "cal.tsv")
    R.build_dump(root, exe, tsv)
    rows = R.load_dump(tsv)
    by_date = collections.defaultdict(list)
    for r in rows:
        by_date[r["date"]].append(r)
    anch = R.Anchors(rows)
    gaps, name_mismatch, out = [], [], []
    for r in rows:
        key, alt, note = R.resolve(r, by_date, anch, entries)
        if key is None or key not in entries or (alt and alt not in entries):
            gaps.append((r["date"].isoformat(), r["choice"], r["rank"], r["name"], key, alt, note))
        # compare the arithmetic weekday position with the week the firmware names
        m = re.match(r"^(\w+day) of the (\d+)(?:st|nd|rd|th) Week of (Ordinary Time|Easter|Lent|Advent)$", r["name"])
        if m and key:
            wk = re.match(r"^(OT|EASTER|LENT|ADV)(\d+)\.(\w+)", key)
            want = {"Ordinary Time": "OT", "Easter": "EASTER", "Lent": "LENT", "Advent": "ADV"}[m.group(3)]
            ok = wk and wk.group(1) == want and int(wk.group(2)) == int(m.group(2)) and \
                R.WD.index(wk.group(3)) == R.WD.index(m.group(1)[:3])
            if not ok:
                if want == "ADV" and re.match(r"^DEC\d+$", key or ""):
                    pass  # Dec 17-24 are keyed by date
                else:
                    name_mismatch.append((r["date"].isoformat(), r["name"], key))
        out.append((r["date"].isoformat(), r["choice"], r["choices"], r["rank"], r["name"], key or "", alt, note))
    if write:
        with open(os.path.join(data, "crosscheck.tsv"), "w", encoding="utf-8") as fh:
            fh.write("#date\tchoice\tchoices\trank\tfirmware name\tkey\talt key\tnote\n")
            for o in out:
                fh.write("\t".join(str(x) for x in o) + "\n")
    days = len(by_date)
    if verbose:
        print("dates: %d  rows (date x choice): %d" % (days, len(rows)))
        print("unresolved rows: %d" % len(gaps))
        for g in gaps[:60]:
            print("  GAP", g)
        print("week-name mismatches: %d" % len(name_mismatch))
        for g in name_mismatch[:20]:
            print("  MISMATCH", g)
    return rows, out, gaps, name_mismatch, entries


# ------------------------------------------------------------------------------- external sources
def page_text(path):
    import html
    t = open(path, encoding="utf-8", errors="replace").read()
    t = re.sub(r"<script.*?</script>|<style.*?</style>", "", t, flags=re.S)
    t = re.sub(r"<[^>]*>", "\n", t)
    t = html.unescape(t)
    return [l.strip() for l in t.split("\n") if l.strip()]


ORDW = {"First": "1", "Second": "2", "Third": "3"}
LONG_BOOKS = {
    "Genesis": "Gn", "Exodus": "Ex", "Leviticus": "Lv", "Numbers": "Nm", "Deuteronomy": "Dt", "Joshua": "Jos",
    "Judges": "Jgs", "Ruth": "Ru", "Samuel": "Sm", "Kings": "Kgs", "Chronicles": "Chr", "Ezra": "Ezr",
    "Nehemiah": "Neh", "Tobit": "Tb", "Judith": "Jdt", "Esther": "Est", "Maccabees": "Mc", "Job": "Jb",
    "Psalm": "Ps", "Psalms": "Ps", "Proverbs": "Prv", "Ecclesiastes": "Eccl", "Song of Songs": "Song",
    "Canticle of Canticles": "Song", "Wisdom": "Wis", "Sirach": "Sir", "Ecclesiasticus": "Sir", "Isaiah": "Is",
    "Jeremiah": "Jer", "Lamentations": "Lam", "Baruch": "Bar", "Ezekiel": "Ez", "Daniel": "Dn", "Hosea": "Hos",
    "Joel": "Jl", "Amos": "Am", "Obadiah": "Ob", "Jonah": "Jon", "Micah": "Mi", "Nahum": "Na", "Habakkuk": "Hb",
    "Zephaniah": "Zep", "Haggai": "Hg", "Zechariah": "Zec", "Malachi": "Mal", "Matthew": "Mt", "Mark": "Mk",
    "Luke": "Lk", "John": "Jn", "Acts of the Apostles": "Acts", "Acts": "Acts", "Romans": "Rom",
    "Corinthians": "Cor", "Galatians": "Gal", "Ephesians": "Eph", "Philippians": "Phil", "Colossians": "Col",
    "Thessalonians": "Thes", "Timothy": "Tm", "Titus": "Ti", "Philemon": "Phlm", "Hebrews": "Heb", "James": "Jas",
    "Peter": "Pt", "Jude": "Jude", "Revelation": "Rv", "Revelation to John": "Rv", "Apocalypse": "Rv",
}
NUMBERED = {"Sm", "Kgs", "Chr", "Mc", "Cor", "Thes", "Tm", "Pt"}
JOHN_EP = "Jn"


def canon(ref):
    """Comparable form: 'Acts 10: 34a, 37-43' -> 'Acts 10:34,37-43' (first alternative, letters dropped)."""
    ref = ref.replace("\u2013", "-").replace("\u2014", "-").replace("\xa0", " ")
    ref = re.sub(r"\(.*?\)", "", ref)
    ref = re.split(r"\s+or\s+", ref.strip())[0].strip(" ,;")
    m = re.match(r"^(First|Second|Third|1|2|3)?\s*([A-Za-z][A-Za-z ]*?)\s+(\d.*)$", ref)
    if not m:
        return ref
    num, name, spec = m.groups()
    name = name.strip()
    num = ORDW.get(num, num)
    if name == "John" and num:
        short = "%s Jn" % num
    elif name in LONG_BOOKS and LONG_BOOKS[name] in NUMBERED and num:
        short = "%s %s" % (num, LONG_BOOKS[name])
    else:
        # already-short forms (our own) keep their abbreviation
        short = LONG_BOOKS.get(name, name)
        if num:
            short = "%s %s" % (num, short)
    short = short.replace("1 Thes", "1 Thes")
    spec = re.sub(r"[a-z]", "", spec).replace(" ", "").replace("+", ",")
    return "%s %s" % (short, spec)


def psalm_chapter(ref):
    m = re.match(r"^[A-Za-z]+ (\d+)", canon(ref))
    return m.group(1) if m else ""


def parse_cg(path):
    """catholicgallery.org daily page -> dict(n, r1, ps, r2, g, verses=[(label, text)])."""
    L = page_text(path)
    d = {"n": None, "r1": "", "ps": "", "r2": "", "g": "", "verses": []}
    for i, l in enumerate(L):
        if l.startswith("Lectionary:"):
            d["n"] = re.sub(r"\D+$", "", l.split(":", 1)[1].strip())
            break
    for i, l in enumerate(L):
        if l == "First Reading:" and not d["r1"] and i + 1 < len(L):
            d["r1"] = L[i + 1]
        elif l == "Responsorial Psalm:" and not d["ps"]:
            d["ps"] = L[i + 1]
        elif l == "Second Reading:" and not d["r2"]:
            d["r2"] = L[i + 1]
        elif l == "Gospel:" and not d["g"] and i + 1 < len(L) and re.search(r"\d", L[i + 1]):
            d["g"] = L[i + 1]
    # verse text of the Gospel
    gi = [i for i, l in enumerate(L) if l.startswith("Gospel:") and i + 2 < len(L) and L[i + 1].endswith(":")]
    for i in gi:
        j = i + 1
        while j < len(L) and not re.match(r"^\d+[a-z]?$", L[j]) and j < i + 6:
            j += 1
        out = []
        while j + 1 < len(L) and re.match(r"^\d+[a-z]?$", L[j]):
            out.append((L[j], L[j + 1]))
            j += 2
        if out:
            d["verses"] = out
            break
    return d


def norm_words(s):
    return re.sub(r"[^a-z]+", "", s.lower())


SPOT = []   # per-date rows of the last compare_external run


def compare_external(ext_dir, out, entries, gospel_dir):
    stats = collections.Counter()
    diffs = []
    del SPOT[:]
    by_date = collections.defaultdict(list)
    for o in out:
        by_date[o[0]].append(o)
    for fn in sorted(os.listdir(ext_dir)):
        if not fn.endswith(".htm"):
            continue
        iso = fn[:-4]
        cg = parse_cg(os.path.join(ext_dir, fn))
        if not cg["n"]:
            stats["unparsed"] += 1
            continue
        cands = [c for c in by_date.get(iso, [])]
        keys = []
        for c in cands:
            keys += [k for k in (c[5], c[6]) if k and k in entries]
        stats["dates"] += 1
        nums = set(cg["n"].split("/"))
        match = [k for k in keys if str(entries[k]["n"]) in nums]
        if not match:
            stats["number differs"] += 1
            diffs.append((iso, "n", cg["n"], [(k, entries[k]["n"]) for k in keys]))
            continue
        stats["number ok"] += 1
        # several candidates (weekday and memorial share a day): take the one agreeing on the first reading
        def agrees(k):
            return canon(cg["r1"]) in {canon(x) for x in [entries[k].get("r1", ""), entries[k].get("alt_r1", "")] +
                                       entries[k].get("r1", "").split(" or ") if x}
        match.sort(key=lambda k: not agrees(k))
        e = entries[match[0]]
        row = [iso, match[0], str(e["n"]), cg["n"]]
        for f in ("r1", "ps", "r2", "g"):
            ours = e.get(f, "")
            theirs = cg[f]
            if f == "g":
                opts = [e.get("g", ""), e.get("gl", ""), e.get("ga", "")] + e.get("g", "").split(" or ")
                ok = canon(theirs) in {canon(x) for x in opts if x}
            elif f == "ps":
                ok = (not ours and not theirs) or psalm_chapter(ours) == psalm_chapter(theirs) or \
                    bool(set(re.findall(r"\d+", ours.split(" ")[1] if " " in ours else "")) &
                         set(re.findall(r"\d+", theirs.split(":")[0])))
            else:
                opts = [e.get(f, ""), e.get("alt_" + f, "")] + e.get(f, "").split(" or ")
                ok = (not ours and not theirs) or canon(theirs) in {canon(x) for x in opts if x}
            stats["%s %s" % (f, "ok" if ok else "DIFF")] += 1
            row.append("ok" if ok else "DIFF: %s | %s" % (theirs, ours))
            if not ok:
                diffs.append((iso, f, cg["n"], theirs, ours))
        SPOT.append(row)
        # Gospel text: compare the shipped Douay text with theirs when both cover the same passage
        if e.get("gf") and cg["verses"] and canon(cg["g"]) == canon(e["g"]):
            mine = open(os.path.join(gospel_dir, e["gf"] + ".txt"), encoding="utf-8").read().split("\n")
            mine = [re.sub(r"^\S+ ", "", l) for l in mine if l and not l.startswith("#")]
            import difflib
            a, b = norm_words(" ".join(mine)), norm_words(" ".join(t for _, t in cg["verses"]))
            ratio = difflib.SequenceMatcher(None, a, b).ratio()
            ok = ratio >= 0.97          # same Challoner text; editions differ in spelling and punctuation
            stats["gospel text " + ("ok" if ok else "DIFF")] += 1
            stats["gospel text identical"] += a == b
            if not ok:
                diffs.append((iso, "gospel text", e["gf"], len(a), len(b), round(ratio, 3)))
    return stats, diffs


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=ROOT)
    ap.add_argument("--no-write", action="store_true")
    ap.add_argument("--external", help="directory of saved catholicgallery.org daily pages named YYYY-MM-DD.htm")
    a = ap.parse_args()
    rows, out, gaps, mism, entries = run(a.root, write=not a.no_write)
    if a.external:
        stats, diffs = compare_external(a.external, out, entries,
                                        os.path.join(a.root, "data", "lectionary", "gospels-dr"))
        print(dict(stats))
        for d in diffs[:200]:
            print("  DIFF", d)
        if not a.no_write:
            with open(os.path.join(a.root, "data", "lectionary", "spotcheck.tsv"), "w", encoding="utf-8") as fh:
                fh.write("#date\tour key\tour Lectionary #\tcatholicgallery.org #\tfirst reading\tpsalm\t"
                         "second reading\tgospel\n")
                for row in SPOT:
                    fh.write("\t".join(row) + "\n")
    sys.exit(1 if gaps or mism else 0)


if __name__ == "__main__":
    main()
