# MISSA music milestone — sourced scores and polyphonic playback

## Current playable repertoire

### Salve Regina — simple tone

- Source: [GregoBase 18969](https://gregobase.selapa.net/chant.php?id=18969)
- Historical source cited there: *Antiphonale Monasticum*, 1934
- GregoBase transcription: Sancti Fructuosi, proofread February 2024; GregoBase GABC data licensed [CC0](https://gregobase.selapa.net/?page_id=2)
- Mode: V as indicated by the source
- 145 pitch events (290 MIDI-equivalent note-on/off transitions)
- Conversion: `tools/gabc_to_events.py` to `app/salve_regina_score.h`
- Status: source-identified authentic melody, playable in a *simplified equal-note rhythmic interpretation*. Phrase divisions have explicit pauses; advanced neumes and editorial rhythm signs are not reconstructed. We have not yet completed note-by-note comparison against the printed staff.

### Holy God, We Praise Thy Name — GROSSER GOTT

- Catholic origin: German tune from *Katholisches Gesangbuch*, 1774
- Historical setting: *Hymns Ancient and Modern*, 1869, as identified by [Church Posting / Open Hymnal's score](https://churchposting.com/hymns/holy-god-we-praise-thy-name/). The same melody and a separate 1819 public-domain four-part harmonization are also [cataloged at Timeless Truths](https://library.timelesstruths.org/music/Holy_God_We_Praise_Your_Name/midi/); do not confuse the two harmonizations.
- Four independently encoded parts in `data/hymns/holy-god-grosser-gott-1869.json`, 32 measures each, in F major and 3/4.
- Soprano 72 notes; alto 64; tenor 64; bass 70. Total 270 notes / 540 transitions.
- Duration: 96 quarter-note beats, default 100 BPM.
- Source score is historical and described as US public domain; the MISSA event transcription is provided under CC0. No modern copyrighted English liturgical texts or lyrics are bundled.
- Compiler: `tools/parts_to_events.py` to `app/holy_god_score.h`.
- English text source for the lyric underlay is Clarence A. Walworth,
  *The Catholic Psalmist*, Dublin, 1858, p. 170. The firmware currently
  plays the hymn without captions. The compiler accepts the checked
  transcription in `data/hymns/holy-god-verses.txt`, with six lines per
  stanza, blank lines between stanzas and `|` between syllables within
  a word. It sets the verse to the soprano onsets and repeats the final
  couplet with the setting. KNOB 2 selects a verse when a text is present.
  [John Julian’s source reference](https://hymnary.org/person/Walworth_CA)
- **Not** a mandated proper chant for every Mass. It is an optional traditional hymn.

### Three seasonal Marian antiphons

| Score | GregoBase CC0 transcription | Printed source for this transcription |
| --- | --- | --- |
| Alma Redemptoris Mater, simple tone | [1851](https://gregobase.selapa.net/chant.php?id=1851) | *Liber Usualis*, 1961, p. 277 |
| Ave Regina Caelorum, simple tone | [2153](https://gregobase.selapa.net/chant.php?id=2153) | *Liber Usualis*, 1961, p. 278 |
| Regina Caeli, simple tone | [2290](https://gregobase.selapa.net/chant.php?id=2290) | *Liber Usualis*, 1961, p. 278 |

Andrew Hinkley transcribed the three entries. The firmware plays the
historic melody from each CC0 transcription with the same equal-note
timing and phrase pauses as Salve Regina. The source GABC and generated
headers are checked by `make -C tests`.
[GregoBase licence and attribution](https://gregobase.selapa.net/?page_id=2)

The generated chant headers retain syllable onsets and durations from
the GABC note groups. The display uses the same Latin letters as the
source and omits editorial accent marks for the device font.

In Cantus, EDIT selects Alma Redemptoris Mater from Advent through February 2,
Ave Regina Caelorum after February 2 through the Triduum, Regina Caeli in
Easter Time, and Salve Regina otherwise. This is a devotional suggestion.
[CMAA traditional seasonal usage](https://churchmusicassociation.org/schola/)

## Playback architecture

`app/music_engine.h`: bounded eight-voice synthesizer event scheduler. Score represents absolute time in ticks (96 quarter-note ticks), MIDI pitch, velocity, note-on/off, and independent part. Playback is sample-clock-based at 44,100 Hz. At equal ticks, note-offs are processed before note-ons; notes are silenced on stop and score end. Voice stealing is deterministic when all eight voices are occupied.

`app/app.c`: three synthetic timbral options (organ-like additive, vowel-like, bell-like additive). These are lightweight electronic approximations, not sampled organ pipes, natural choir voices, or sung syllables. The system supports live keyboard playing while a score is active (currently one simultaneous live key).

## FM-1 controls

See [the manual](MANUAL.md#cantus) and [full button map](CONTROLS.md).
SAVE stores the selected score, part, tempo and timbre.

## Reproduce and test

```sh
python3 tools/gabc_to_events.py data/chants/salve-regina-simple-18969.gabc app/salve_regina_score.h --check
python3 tools/parts_to_events.py data/hymns/holy-god-grosser-gott-1869.json app/holy_god_score.h --check
python3 -m unittest discover -s tests -v
cc -std=c99 -Wall -Wextra -Werror tests/music_c.c -o /tmp/missa-music && /tmp/missa-music
```

Firmware host compilation and scripted audio/navigation tests run through GitHub Actions: `.github/workflows/host.yml` using the external `charlesvestal/fm1-base` host target.

## In the recordings

The sound check uses actual score playback through fm1-base’s host audio
path. The emulator provides a second recording from the packaged firmware.
See [the audio notes](evidence/README.md) for levels and method. Chant
phrasing and an independent comparison against the historical four-part
printing remain open. Hardware listening is pending.
