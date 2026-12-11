# MISSA church UI

All four modes share a stone arch, a parish board and a rose window keyed to the
selected date. Missa shows the observance and rank with a crucifix, candles and
an altar frontal. It depicts a static devotional setting. Calendarium shows the
season, vestment colour and both cycles. Cantus displays the score and source
with an organ loft and a four-line staff that lights sounding notes.
Rosarium shows five decades and the pendant, with the bead or prayer location
lit as the user advances.

The preview reproduced the old 144-row canvas cut. The parish board now draws
in a 96-row strip, with the mode drawn in a 144-row strip. Date or colour changes
update both. Playback and prayer changes update the lower strip, and an idle
frame issues no blit. The preview uses fm1-base's Barlow font metrics and
writes its PNGs using Python's standard library. Firmware artwork uses drawing
primitives. [Art and type provenance](docs/ART.md)

The C calendar uses the Python reference rules, including Sunday Ascension by
default. It supports the Thursday rule for tests and future provincial
selection. Rose is used for Gaudete and Laetare. On All Souls, EDIT in Calendarium
toggles the optional black for the current session. Violet remains the default.
The date is selected manually. The covered observances match the reference
engine, with generic Sunday and weekday labels for the remaining dates.

## Screenshots

| Mode | Captures |
| --- | --- |
| Missa | [All Souls in violet](docs/screens/missa.png) |
| Calendarium | [Black](docs/screens/calendarium-black.png), [green](docs/screens/calendarium.png), [rose](docs/screens/calendarium-rose.png), [white](docs/screens/calendarium-white.png), [red](docs/screens/calendarium-red.png) |
| Cantus, chant | [Stopped](docs/screens/cantus-stopped.png), [playing](docs/screens/cantus-playing.png), [next note](docs/screens/cantus-next-note.png), [paused](docs/screens/cantus-paused.png), [complete](docs/screens/cantus-complete.png) |
| Cantus, hymn and exercise | [All parts](docs/screens/cantus-hymn.png), [soprano](docs/screens/cantus-soprano.png), [alto](docs/screens/cantus-alto.png), [tenor](docs/screens/cantus-tenor.png), [bass](docs/screens/cantus-bass.png), [practice](docs/screens/cantus-practice.png) |
| Rosarium | [Opening cross](docs/screens/rosarium.png), [introductory Our Father](docs/screens/rosarium-our-father.png), [Luminous decade](docs/screens/rosarium-decade.png), [Sorrowful decade](docs/screens/rosarium-sorrowful.png), [Glorious concluding prayer](docs/screens/rosarium-concluding-prayer.png), [closing cross](docs/screens/rosarium-closing.png) |

## UI review at 240×240

| Check | Screen review |
| --- | --- |
| Motivation | The arch frames the parish board, glass and frontal show the day's colour, and highlights indicate sounding notes or the current prayer. |
| Eyebrows | The date and mode labels orient the reader. Numeric labels give the date, tempo or decade. |
| Telemetry | Playback state appears as a plain label. Highlighting follows playback and prayer progress. |
| Leakage | On-screen copy concerns days, prayers, music and physical controls. |
| Copy voice | Plain names, ranks and button hints. |
| Containers | One architectural frame. Typography, spacing and rules organize the content. |
| Iconography | Crucifix, candles, pipes and beads use simple silhouettes and a common metal-and-stone palette. |

## Verification

```text
make -C tests
Calendar C: 42 USCCB dates, both Ascension rules, cycles, colours and boundaries passed
Ran 16 tests
OK
Rosary and music C binaries exited successfully
Salve Regina: 145 notes, 5776 ticks
SATB: 270 notes, four parts, 9216 ticks

make -C tools/preview
Preview: 0 canvas cuts; idle, note advance, pause and completion checks passed

Calendar parity: 109573 dates × 2 Ascension rules passed

fm1-base host smoke
  ok peak -29.3 dBFS (min -40)
  ok peak -18.1 dBFS (min -40)
  ok peak -10.2 dBFS (min -40)
  ok store_writes == 1
  5014 ms simulated, 25 blits, render 0.3% of real time (host CPU)
```

The native host build and smoke test used
[fm1-base 146c05c](https://github.com/charlesvestal/fm1-base/tree/146c05cbfff401566e0d139177ea7a2c774a7b0a).
The Missa PNG matched the upstream host capture pixel for pixel.
Upstream emitted signedness and unused-variable warnings. The builder also
reported the existing missing release metadata.

Physical FM-1 operation, LCD appearance and frame timing remain unverified.
The JieLi firmware build and flashable package remain unverified. The calendar
is partial, including generic results for most weekdays and no local propers
or complete memorial calendar. The staff follows the existing score events.
Salve Regina retains the equal-note transcription timing.
