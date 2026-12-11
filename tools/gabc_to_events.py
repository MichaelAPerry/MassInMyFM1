#!/usr/bin/env python3
"""Build a deterministic FM-1 note-event array from limited GABC c4 monophony.

Conservative pitch-only interpretation: each note gets an equal short duration.
Complex signs are retained in the source but not interpreted rhythmically.
This is deliberately NOT a general-purpose Gregorian notation renderer.
"""
from __future__ import annotations
import argparse
import json
from pathlib import Path
import re
import unicodedata

# c4: c at F4, and steps of the F diatonic mode through j = F5.
MIDI = dict(zip("cdefghijk", (65, 67, 69, 70, 72, 74, 76, 77, 79)))
NOTE_TICKS = 32
GATE_TICKS = 28


def convert(text: str) -> tuple[list[tuple[int,int,int,int,int]], int]:
    events, end, _ = convert_with_words(text)
    return events, end


def convert_with_words(text):
    if "%%" not in text:
        raise ValueError("missing GABC header terminator")
    body = text.split("%%",1)[1]
    groups = re.findall(r"([^()]*)\(([^)]*)\)", body)
    if not groups or groups[0][1] != "c4":
        raise ValueError("currently only initial c4 clef is supported")
    events: list[tuple[int,int,int,int,int]] = []
    tick = 0
    words = []
    phrase = True
    for label, group in groups[1:]:
        if not group:
            continue
        if group.startswith(("c1","c2","c3","c4","f1","f2","f3","f4")):
            raise ValueError("mid-score clef changes require manual handling")
        if group.startswith("::"):
            tick += 96
            phrase = True
            continue
        if group.startswith(";"):
            tick += 64
            continue
        if group.startswith(":"):
            tick += 32
            continue
        if group.startswith("`"):
            tick += 16
            continue
        clean = re.sub(r"\[[^]]*\]", "", group)
        # In this corpus the only accidental is i-flat. The marker itself
        # has no duration. Each affected note group explicitly marks it.
        flat = "ix" in clean
        clean = clean.replace("ix", "")
        if re.search(r"[xy#]", clean):
            raise ValueError(f"unsupported accidental/glyph in {group!r}")
        start = tick
        for ch in clean:
            if ch not in MIDI:
                continue
            note = MIDI[ch] - (flat and ch == "i")
            events.append((tick,note,100,1,0))
            events.append((tick+GATE_TICKS,note,0,0,0))
            tick += NOTE_TICKS
        if tick > start:
            label = re.sub(r"<[^>]+>|[{}*]", "", label)
            space = label[:1].isspace()
            label = re.sub(r"\s+([:;,])", r"\1", label.strip())
            if label:
                prefix = "\n" if phrase else " " if space else ""
                words.append([start, tick, prefix + label])
                phrase = False
            elif words:
                words[-1][1] = tick
    if not events or tick > 65000:
        raise ValueError("empty or oversized chant")
    return sorted(events, key=lambda e:(e[0],e[3],e[1])), tick+32, words


def header(events: list[tuple[int,int,int,int,int]], end: int, symbol="salve_regina", source="ID 18969, Salve Regina simple tone") -> str:
    lines = [
        "/* SPDX-License-Identifier: CC0-1.0 */",
        f"/* Generated from GregoBase {source}.",
        " * Equal-note timing is a MISSA editorial rendering; see source metadata.",
        " * DO NOT edit by hand: tools/gabc_to_events.py */",
        "#pragma once",
        '#include "music_engine.h"',
        f"static const missa_event missa_{symbol}[] = {{"
    ]
    for tick,note,vel,on,part in events:
        lines.append(f"    {{{tick},{note},{vel},{on},{part}}},")
    macro = "SALVE" if symbol == "salve_regina" else symbol.upper()
    lines.extend((
        "};",
        f"#define MISSA_{macro}_END {end}u",
        f"#define MISSA_{macro}_COUNT ((uint16_t)(sizeof missa_{symbol} / sizeof missa_{symbol}[0]))",
        "",
    ))
    return "\n".join(lines)


def main() -> None:
    ap=argparse.ArgumentParser()
    ap.add_argument("source",type=Path)
    ap.add_argument("output",type=Path)
    ap.add_argument("--check",action="store_true",help="assert output is up to date without writing")
    ap.add_argument("--symbol", default="salve_regina", choices=("salve_regina", "alma", "ave_regina", "regina_caeli"))
    args=ap.parse_args()
    text = args.source.read_text(encoding="utf-8")
    events, end, words = convert_with_words(text)
    title = re.search(r"^name:\s*(.*?);", text, re.MULTILINE)[1]
    if args.symbol == "salve_regina":
        result = header(events, end)
    else:
        source_id = args.source.stem.rsplit("-", 1)[1]
        source = unicodedata.normalize("NFKD", title).encode("ascii", "ignore").decode()
        result = header(events, end, args.symbol, f"ID {source_id}, {source}")
    result += '#include "timed_text.h"\n'
    result += f"static const missa_caption missa_{args.symbol}_words[] = {{\n"
    for start, finish, label in words:
        label = label.replace("æ", "ae").replace("œ", "oe")
        label = unicodedata.normalize("NFKD", label).encode("ascii", "ignore").decode()
        result += f"    {{{start},{finish},{json.dumps(label)}}},\n"
    result += "};\n"
    if args.check:
        if args.output.read_text(encoding="utf-8") != result:
            raise SystemExit("generated chant header is stale")
    else:
        args.output.write_text(result,encoding="utf-8")
    print(f"{title}: {len(events)//2} notes, {end} ticks")


if __name__=="__main__":
    main()
