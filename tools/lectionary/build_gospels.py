#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Extract the Douay-Rheims (Challoner) Gospel passages named in data/lectionary/references.json.

Source text: Project Gutenberg eBook #1581, "The Bible, Douay-Rheims, Complete" (public domain),
cached as --dr FILE (download: https://www.gutenberg.org/cache/epub/1581/pg1581.txt).

One file per Lectionary number (suffix -A/-B/-C where one number carries several Gospels):
  line 1   '# <ref> (Douay-Rheims, Challoner) L<number>'
  further '#' lines: form (short/long) and remarks
  then one verse per line: '<verse> <text>'
"""
import argparse
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from lectionary_lib import SHORT_TO_LONG, parse_spec  # noqa: E402

GOSPELS = {"Mt": "Matthew", "Mk": "Mark", "Lk": "Luke", "Jn": "John"}


def load_dr(path):
    lines = open(path, encoding="utf-8").read().split("\n")
    start = next(i for i, l in enumerate(lines) if l == "Matthew Chapter 1" and i > 5000)
    end = next(i for i, l in enumerate(lines) if l == "Acts Chapter 1" and i > start)
    verses = {}
    book = None
    i = start
    cur = None
    while i < end:
        l = lines[i]
        m = re.match(r"^(Matthew|Mark|Luke|John) Chapter (\d+)$", l)
        if m:
            book = m.group(1)
            cur = None
        vm = re.match(r"^(\d+):(\d+)\. (.*)$", l)
        if vm and book:
            cur = (book, int(vm.group(1)), int(vm.group(2)))
            verses[cur] = vm.group(3)
        elif cur and l.strip() and not re.match(r"^[A-Z][a-z]+ Chapter", l):
            # continuation of the verse (verse paragraphs end at a blank line; notes follow after one)
            if lines[i - 1].strip():
                verses[cur] += " " + l.strip()
            else:
                cur = None
        elif not l.strip():
            pass
        i += 1
    ascii_fix = {"\u00e6": "ae", "\u00c6": "Ae", "\u0153": "oe", "\u0152": "Oe"}

    def clean(v):
        for a, b in ascii_fix.items():
            v = v.replace(a, b)
        return re.sub(r"\s+", " ", v).strip()
    return {k: clean(v) for k, v in verses.items()}


def modern_to_dr(book, c, v):
    """Map a modern (Lectionary) Gospel verse to the Douay-Rheims verse(s) carrying the same text.
    The Douay follows the Vulgate verse division, which differs from modern Bibles in a few Gospel chapters:
      Mk 4    modern 40+41 are one verse (DR 4:40)
      Mk 8-9  modern 9:1 is DR 8:39; modern 9:n (n>=2) is DR 9:n-1
      Jn 6    modern 6:51 is DR 6:51+52; modern 6:n (n>=52) is DR 6:n+1
      Mt 17   modern 17:14-27 are numbered differently (not used by any shipped Gospel)
      Jn 11   modern 11:48-57 are numbered differently (not used by any shipped Gospel)"""
    if book == "Mark":
        if c == 4 and v == 41:
            return [(4, 40)], True
        if c == 9:
            return ([(8, 39)] if v == 1 else [(9, v - 1)]), True
    if book == "John" and c == 6:
        if v == 51:
            return [(6, 51), (6, 52)], True
        if v >= 52:
            return [(6, v + 1)], True
    if book == "Matthew" and c == 17 and v >= 14:
        raise ValueError("Mt 17:%d: DR numbering differs, add a mapping" % v)
    if book == "John" and c == 11 and v >= 48:
        raise ValueError("Jn 11:%d: DR numbering differs, add a mapping" % v)
    return [(c, v)], False


def passage(verses, ref):
    """-> (list of (label, text), missing list, partial list, renumbered flag). label = modern verse number(s)."""
    book_s, spec = ref.split(" ", 1)
    book = GOSPELS[book_s]
    spans = parse_spec(spec)
    partial = re.findall(r"(?<![\d])(\d+[a-z]+)", spec.replace(" ", ""))
    out, missing = [], []
    renum = False
    last_dr = None
    for (c1, v1), (c2, v2) in spans:
        c, v = c1, v1
        guard = 0
        while (c, v) <= (c2, v2) and guard < 400:
            guard += 1
            dr, changed = modern_to_dr(book, c, v)
            renum = renum or changed
            if not all((book, dc, dv) in verses for dc, dv in dr):
                # modern chapter may continue in the next chapter of the same span
                if v > 1 and (book, c + 1, 1) in verses and (c + 1, 1) <= (c2, v2) and c < c2:
                    c, v = c + 1, 1
                    continue
                missing.append((c, v))
                v += 1
                continue
            label = ("%d" % v) if c == c1 else ("%d:%d" % (c, v))
            if dr == last_dr and out:
                # modern verses that share one DR verse: widen the label of the previous line
                prev_label, prev_text = out[-1]
                first = prev_label.split("-")[0]
                out[-1] = ("%s-%s" % (first, v), prev_text)
            else:
                out.append((label, " ".join(verses[(book, dc, dv)] for dc, dv in dr)))
            last_dr = dr
            v += 1
    return out, missing, partial, renum


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dr", required=True)
    ap.add_argument("--data", default="data/lectionary")
    a = ap.parse_args()
    ref_doc = json.load(open(os.path.join(a.data, "references.json"), encoding="utf-8"))
    E = ref_doc["entries"]
    verses = load_dr(a.dr)
    outdir = os.path.join(a.data, "gospels-dr")
    os.makedirs(outdir, exist_ok=True)
    jobs = {}   # file stem -> (ref, number, long ref, keys)
    for k, e in E.items():
        for gfld, ffld, lfld in (("g", "gf", "gl"), ("alt_g", "alt_gf", None)):
            if e.get(ffld):
                stem = e[ffld]
                j = jobs.setdefault(stem, {"ref": e[gfld], "n": e["n"], "long": e.get(lfld) if lfld else None,
                                           "keys": []})
                assert j["ref"] == e[gfld], (stem, j["ref"], e[gfld])
                j["keys"].append(k)
    index, problems = [], []
    for stem in sorted(jobs):
        j = jobs[stem]
        ref = j["ref"]
        # 'Jn 12:24-26' style only; a Gospel alternative with two passages is joined with ';'
        text, missing, partial, renum = passage(verses, ref)
        if missing or not text:
            problems.append((stem, ref, missing))
        head = ["# %s (Douay-Rheims, Challoner) L%s" % (ref, j["n"])]
        if j["long"]:
            head.append("# SHORT FORM (the Lectionary also offers the long form %s)" % j["long"])
        if partial:
            head.append("# the Lectionary reads only part of verse(s) %s; whole verses are given" %
                        ", ".join(partial))
        if missing:
            head.append("# verses absent from the Douay-Rheims numbering: %s" %
                        ", ".join("%d:%d" % m for m in missing))
        if renum:
            head.append("# verse numbers are the Lectionary's (modern); the Douay-Rheims numbers this chapter "
                        "differently, the text is the same")
        body = ["%s %s" % (lab, t) for lab, t in text]
        with open(os.path.join(outdir, stem + ".txt"), "w", encoding="utf-8", newline="\n") as fh:
            fh.write("\n".join(head + body) + "\n")
        index.append((stem, ref, "short" if j["long"] else "", j["long"] or "", j["n"],
                      os.path.getsize(os.path.join(outdir, stem + ".txt")), " ".join(sorted(set(j["keys"])))))
    with open(os.path.join(outdir, "index.tsv"), "w", encoding="utf-8") as fh:
        fh.write("#file\tref\tform\tlong form\tlectionary\tbytes\tused by\n")
        for row in index:
            fh.write("\t".join(str(x) for x in row) + "\n")
    print("%d gospel files, %d bytes" % (len(index), sum(r[5] for r in index)))
    for p in problems:
        print("PROBLEM", p)


if __name__ == "__main__":
    main()
