# SPDX-License-Identifier: MIT
"""Shared helpers for the MISSA lectionary data tools.

* HTML table parsing for the catholic-resources.org lectionary pages.
* Citation normalisation: long book names -> short abbreviations that fit a
  240 px line ("Isa 2:1-5" -> "Is 2:1-5", "Matt 24:37-44" -> "Mt 24:37-44").
* Verse-range parsing used by the Gospel extractor and by the tests.
"""
import html
import re

# Felix Just / USCCB long names -> short display abbreviations (NAB-style).
BOOKS = {
    "Gen": "Gn", "Exod": "Ex", "Lev": "Lv", "Num": "Nm", "Deut": "Dt",
    "Josh": "Jos", "Judg": "Jgs", "Ruth": "Ru", "1 Sam": "1 Sm", "2 Sam": "2 Sm",
    "1 Kgs": "1 Kgs", "2 Kgs": "2 Kgs", "1 Chr": "1 Chr", "2 Chr": "2 Chr",
    "Ezra": "Ezr", "Neh": "Neh", "Tob": "Tb", "Jdt": "Jdt", "Esth": "Est",
    "1 Macc": "1 Mc", "2 Macc": "2 Mc", "Job": "Jb", "Ps": "Ps", "Prov": "Prv",
    "Eccl": "Eccl", "Cant": "Song", "Wis": "Wis", "Sir": "Sir", "Isa": "Is",
    "Jer": "Jer", "Lam": "Lam", "Bar": "Bar", "Ezek": "Ez", "Dan": "Dn",
    "Hos": "Hos", "Joel": "Jl", "Amos": "Am", "Obad": "Ob", "Jon": "Jon", "Jonah": "Jon",
    "Mic": "Mi", "Nah": "Na", "Hab": "Hb", "Zeph": "Zep", "Hag": "Hg",
    "Zech": "Zec", "Mal": "Mal",
    "Matt": "Mt", "Mark": "Mk", "Luke": "Lk", "John": "Jn", "Acts": "Acts",
    "Rom": "Rom", "1 Cor": "1 Cor", "2 Cor": "2 Cor", "Gal": "Gal", "Eph": "Eph",
    "Phil": "Phil", "Col": "Col", "1 Thess": "1 Thes", "2 Thess": "2 Thes",
    "1 Tim": "1 Tm", "2 Tim": "2 Tm", "Titus": "Ti", "Phlm": "Phlm",
    "Heb": "Heb", "Jas": "Jas", "1 Pet": "1 Pt", "2 Pet": "2 Pt",
    "1 John": "1 Jn", "2 John": "2 Jn", "3 John": "3 Jn", "Jude": "Jude",
    "Rev": "Rv",
}
# Accept the short forms (and a few spelling variants) as input too.
BOOK_ALIASES = {
    "Esth": "Esth", "Est": "Esth", "Song": "Cant", "Is": "Isa", "Ez": "Ezek",
    "Dn": "Dan", "Jl": "Joel", "Am": "Amos", "Mt": "Matt", "Mk": "Mark",
    "Lk": "Luke", "Jn": "John", "Ti": "Titus", "Rv": "Rev",
}
SHORT_TO_LONG = {v: k for k, v in BOOKS.items()}
_BOOK_RE = "|".join(sorted((re.escape(b) for b in BOOKS), key=len, reverse=True))
BOOK_PREFIX = re.compile(r"^(?P<book>(?:%s))\b\.?\s*(?P<rest>.*)$" % _BOOK_RE, re.S)


def cells(row):
    out = []
    for m in re.finditer(r"<t[dh]([^>]*)>(.*?)</t[dh]>", row, re.S):
        c = m.group(2)
        c = re.sub(r"<sup>(.*?)</sup>", r"\1", c)
        c = re.sub(r"<br\s*/?>", " / ", c)
        c = re.sub(r"<[^>]*>", "", c)
        c = html.unescape(c).replace("\xa0", " ")
        c = re.sub(r"\s+", " ", c).strip()
        out.append(c)
        cs = re.search(r'colspan="?(\d+)', m.group(1))
        if cs:
            out += [""] * (int(cs.group(1)) - 1)
    return out


def table_rows(path):
    text = open(path, encoding="utf-8", errors="replace").read()
    rows = []
    for m in re.finditer(r"<tr[^>]*>(.*?)</tr>", text, re.S):
        c = cells(m.group(1))
        if c and any(c):
            rows.append(c)
    return rows


def clean_dashes(s):
    return s.replace("—", "-").replace("–", "-").replace("−", "-")


def abbreviate(segment):
    """'Isa 2:1-5' -> 'Is 2:1-5'. Segments without a book name are returned as is."""
    segment = segment.strip()
    m = BOOK_PREFIX.match(segment)
    if not m:
        return segment
    return "%s %s" % (BOOKS[m.group("book")], m.group("rest").strip())


NOISE = [
    r"\((?:diff|new|note)\)", r"\(\s*Vg\s*\)", r"- Vg", r"\[[^\]]*\]", r"\*+", "†+",
    r"\(or, in Year [A-C][^)]*\)", r"\(no bibl\. ref\.\)", r"\(non-biblical[^)]*\)",
    r"\(see [^)]*\)",
]


def strip_noise(s):
    s = clean_dashes(s)
    s = re.sub(r"\s*/\s*Qoh", "", s)
    s = re.sub(r"(?<=[\d*a-z])or\s+(?=[1-3]? ?[A-Z])", " or ", s)   # '...15*or Isa' / '...21or Ps'
    s = s.replace("*or", "* or")
    s = re.sub(r"\s+/\s+", " ", s)          # <br> joins
    for pat in NOISE:
        s = re.sub(pat, "", s)
    s = re.sub(r"\s*\(#\d+(?:\.\d+)?\)", "", s)
    s = re.sub(r"\s*=\s*.*$", "", s)                 # '= Sir 3:2-6 - Gk' alternate versification
    s = re.sub(r"\s+-\s+[A-Za-z][A-Za-z&' ]*?(?=\s+or\s+|$)", "", s)   # '- Temptation' captions
    s = re.sub(r"\s+", " ", s).strip(" ,;")
    return s


def split_alternatives(s):
    """Split 'A or B or C' (not 'or' inside a reference)."""
    parts = re.split(r"\s+or\s+|,\s*or\s+|;\s*or\s+", s)
    return [p.strip(" ,;") for p in parts if p.strip(" ,;")]


def norm_ref(s, one=False):
    """Normalise a Felix Just citation cell to MISSA short form.
    Alternatives ('or') are kept, joined by ' or '. Alternatives that lack a book
    name inherit the previous one only implicitly (they are length variants)."""
    s = strip_noise(s)
    s = re.sub(r"^(?:opt(?:ional)?\.?:\s*)", "", s, flags=re.I)
    if not s or s in (".", "x", "_"):
        return ""
    parts = split_alternatives(s)
    out = []
    for p in parts:
        p = re.sub(r"^(?:opt(?:ional)?\.?:\s*)", "", p, flags=re.I)
        p = re.sub(r"\s*\+\s*", ", ", p)
        out.append(abbreviate(p))
    if one:
        out = out[:1]
    return " or ".join(out)


def psalm_short(s):
    """Responsorial psalm cell -> 'Ps 122' (chapter only) or 'Lk 1' for canticles."""
    s = strip_noise(s)
    s = re.sub(r"^(?:opt(?:ional)?\.?:\s*)", "", s, flags=re.I)
    if not s or s in (".", "x", "_"):
        return ""
    first = split_alternatives(s)[0]
    m = BOOK_PREFIX.match(first)
    if not m:
        return first
    book = BOOKS[m.group("book")]
    rest = m.group("rest")
    chap = re.match(r"(\d+)", rest)
    if not chap:
        return "%s" % book
    ch = chap.group(1)
    if book == "Ps":
        # Ps 42:2, 3; 43:3, 4 -> Ps 42-43
        second = re.search(r";\s*(\d+):", rest)
        if second and second.group(1) != ch:
            return "Ps %s-%s" % (ch, second.group(1))
        return "Ps %s" % ch
    second = re.search(r";\s*(\d+):", rest)
    if second and second.group(1) != ch:
        return "%s %s-%s" % (book, ch, second.group(1))
    return "%s %s" % (book, ch)


ALLELUIA_DROP = re.compile(r"(no bibl|non-biblical|O Antiphons|Te Deum|SEQUENCE|^\s*$)", re.I)


def alleluia_short(s):
    s = clean_dashes(s)
    s = re.sub(r"\s*\(#\d+(?:\.\d+)?\)", "", s)
    s = re.sub(r"Sequence:.*?Alleluia:", "", s, flags=re.I)
    s = re.sub(r"SEQUENCE:.*?Alleluia:", "", s)
    s = re.sub(r"\[[^\]]*\]", "", s)
    if ALLELUIA_DROP.search(s) and not re.search(r"\d", s):
        return ""
    s = re.sub(r"\(cited in [^)]*\)", "", s)
    s = re.sub(r"\(see [^)]*\)", "", s)
    s = re.sub(r"\(no bibl\. ref\.\)", "", s)
    s = re.sub(r"\b(?:cf\.|See|see|Cf\.)\s*", "", s)
    s = re.sub(r"\s+/\s+", " ", s)
    first = re.split(r"\s+or\s+|;\s*", s)[0] if re.search(r"\sor\s", s) else s
    first = re.sub(r"\s*\+\s*", ", ", first).strip(" ,;")
    first = re.sub(r"\s+", " ", first)
    if not re.search(r"[A-Za-z]+\s*\d", first):
        return ""
    return "; ".join(abbreviate(p) for p in first.split("; "))


# ---------------------------------------------------------------------------
# Verse ranges
# ---------------------------------------------------------------------------
REF_RE = re.compile(r"^(?P<book>(?:[123] )?[A-Za-z]+) (?P<spec>(?:\d|[A-F]:).*)$")


SINGLE_CHAPTER = {"Phlm", "Jude", "2 Jn", "3 Jn", "Ob"}


def parse_spec(spec, chapter=None):
    """Parse '9:35-10:1, 5a, 6-8' or '4:12-17; 5:1' into [(chapter, verse, letter)] spans.
    Returns a list of ((c1, v1), (c2, v2)) inclusive verse spans (letters dropped)."""
    spec = clean_dashes(spec.replace(" ", ""))
    spans = []
    chap = chapter
    for chunk in re.split(r"[;,]", spec):
        if not chunk:
            continue
        m = re.match(r"^(?:(\d+|[A-F]):)?(\d+)[a-z]*(?:-(?:(\d+|[A-F]):)?(\d+)[a-z]*)?$", chunk)
        if not m:
            raise ValueError("cannot parse %r in %r" % (chunk, spec))
        c1, v1, c2, v2 = m.groups()
        if c1:
            chap = int(c1) if c1.isdigit() else 1000 + ord(c1)
        if chap is None:
            raise ValueError("no chapter in %r" % spec)
        start = (chap, int(v1))
        if v2 is None:
            end = start
        else:
            if c2:
                chap = int(c2) if c2.isdigit() else 1000 + ord(c2)
            end = (chap, int(v2))
        spans.append((start, end))
    return spans


def ref_is_valid(ref):
    """True if every alternative in a MISSA ref parses (book + verse spec)."""
    last_book = None
    for alt in ref.split(" or "):
        alt = alt.strip()
        m = REF_RE.match(alt)
        if m:
            last_book = m.group("book")
            spec = m.group("spec")
        elif last_book and re.match(r"^\d", alt):
            spec = alt
        else:
            return False
        try:
            if "Ps" == last_book:
                continue
            if re.match(r"^\d+(-\d+)?$", spec) and last_book not in SINGLE_CHAPTER:
                continue  # whole chapter(s) such as Ps 122
            parse_spec(spec, 1 if last_book in SINGLE_CHAPTER else None)
        except ValueError:
            return False
    return True
