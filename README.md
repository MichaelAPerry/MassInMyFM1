# MISSA — Mass in a Box

A Roman Catholic musical prayerbook, devotional Rosary companion, and tiny sacred-music instrument for the M-VAVE FM-1.

**Status:** FM-1 host simulator builds and scripted audio/navigation tests pass. **Not yet device-tested or released as an installable firmware image.** Developed on [fm1-base](https://github.com/charlesvestal/fm1-base) (MPL-2.0 upstream).

## Current modes

- **Missa** — a parish board and altar with the day's observance, rank and liturgical colour. The Order-of-Mass music list remains unfinished.
- **Calendarium** — the selected date, season, liturgical colour and Lectionary cycles. OCT +/− changes the date. EDIT on All Souls switches between violet and black for the session.
- **Cantus** — *Salve Regina* (simple tone, Gregorian chant) and *Holy God, We Praise Thy Name* (GROSSER GOTT in four parts). A four-line staff follows the notes during playback. Organ, choir and bell timbres, tempo, pause/stop, and SATB part isolation are available.
- **Rosarium** — a five-decade rosary with the current bead and prayer shown. EDIT changes the mystery set. PLAY moves forward and SEQ moves back. SAVE keeps the selected date and Rosary position.

SEL cycles the modes and HOME returns to Missa. To generate the [240×240 screen previews](docs/screens/), run `make -C tools/preview`.

## Sources and license

Both musical works are identifiable historical compositions, not generative imitations. The Salve Regina transcription is CC0 from [GregoBase](https://gregobase.selapa.net/chant.php?id=18969), but its timing is currently an **editorial equal-note adaptation** rather than an authoritative chant-rhythm reconstruction. GROSSER GOTT uses a historic public-domain four-part setting derived from printed/historical music data and identified in [the Open Hymnal/Church Posting source](https://churchposting.com/hymns/holy-god-we-praise-thy-name/). See [docs/MUSIC.md](docs/MUSIC.md) for full provenance and limitations.

## Repository

- `app/` — native FM-1 C app, audio engine, symbolic scores, tiny UI, Rosary step logic.
- `missa/` — portable Catholic reference calendar and Rosary models.
- `data/chants/`, `data/hymns/` — traceable symbolic source notation and metadata.
- `tools/` — deterministic score compilers; do not parse XML/GABC on the device.
- `tests/` — C/Python unit suites and scripted FM-1 host emulator interaction tests.
- `docs/MUSIC.md` — music features, provenance, timing choices and controls.
- `docs/BUILD.md` — host framework and installation caveats.

## Run reference tests

```sh
make -C tests
```

CI workflows: [reference tests](.github/workflows/tests.yml), [FM-1 host simulator and scripted audio test](.github/workflows/host.yml).

## Scope and safety

Designed for prayer, listening and liturgical study, never to simulate the Eucharist or substitute for attendance at Mass. Current U.S. Catholic calendar rules are incomplete and provisional. There is no assumed battery-backed RTC; users manually select the date. Physical FM-1 validation, toolchain build, formal licensing audit and installable release are outstanding.
