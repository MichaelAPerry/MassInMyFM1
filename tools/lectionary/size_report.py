#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Size report for data/lectionary: raw bytes and zlib level 9 estimates (flash planning, budget about 200 KB)."""
import os
import sys
import zlib

root = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "data", "lectionary")
gdir = os.path.join(root, "gospels-dr")


def rd(p):
    with open(p, "rb") as fh:
        return fh.read()


def z(b):
    return len(zlib.compress(b, 9))


files = sorted(f for f in os.listdir(gdir) if f.endswith(".txt"))
refs_tsv, refs_json = rd(os.path.join(root, "references.tsv")), rd(os.path.join(root, "references.json"))
bodies = []
for f in files:
    t = rd(os.path.join(gdir, f)).decode("utf-8").split("\n")
    bodies.append("\n".join(l for l in t if not l.startswith("#")).encode("utf-8"))
gos_full = b"".join(rd(os.path.join(gdir, f)) for f in files)
gos_body = b"".join(bodies)
# "extras": Triduum, Easter Vigil, vigil Masses, All Souls, optional alternates
extras = {"L039", "L040", "L041-A", "L041-B", "L041-C", "L586", "L590", "L621", "L062", "L013", "L014", "L015",
          "L668", "L063-B", "L063-C"}
ex_body = b"".join(b for f, b in zip(files, bodies) if f[:-4] in extras)
lines = []
lines.append("MISSA lectionary data size report (budget about 200 KB for everything)")
lines.append("")
lines.append("%-46s %9s %9s" % ("", "raw", "zlib -9"))
lines.append("%-46s %9d %9d" % ("references.tsv (flash form, %d rows)" % (refs_tsv.count(b"\n") - 1),
                                 len(refs_tsv), z(refs_tsv)))
lines.append("%-46s %9d %9d" % ("references.json (same data, with names/maps)", len(refs_json), z(refs_json)))
lines.append("%-46s %9d %9d" % ("gospels-dr, %d files, headers included" % len(files), len(gos_full), z(gos_full)))
lines.append("%-46s %9d %9d" % ("gospels-dr, text only (no # header lines)", len(gos_body), z(gos_body)))
lines.append("%-46s %9d %9d" % ("  of which Triduum/vigils/extras (%d files)" % len(extras & {f[:-4] for f in files}),
                                 len(ex_body), z(ex_body)))
lines.append("%-46s %9d %9d" % ("references.tsv + gospels text only",
                                 len(refs_tsv) + len(gos_body), z(refs_tsv + gos_body)))
lines.append("%-46s %9d %9d" % ("references.tsv + gospels with headers",
                                 len(refs_tsv) + len(gos_full), z(refs_tsv + gos_full)))
per = sum(z(b) for b in bodies)
lines.append("%-46s %9s %9d" % ("sum of per-file zlib (random access, no shared dictionary)", "", per))
lines.append("")
lines.append("Largest Gospel files (raw bytes, text only):")
for f, b in sorted(zip(files, bodies), key=lambda x: -len(x[1]))[:8]:
    lines.append("  %-10s %6d" % (f, len(b)))
out = "\n".join(lines) + "\n"
with open(os.path.join(root, "SIZE.txt"), "w", encoding="utf-8") as fh:
    fh.write(out)
sys.stdout.write(out)
