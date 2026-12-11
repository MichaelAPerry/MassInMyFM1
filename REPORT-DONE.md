# MISSA review round 3

[Current review and checks](#round-5)

| Item | Before | After |
| --- | --- | --- |
| 1. Chant staff | Notes along a roughly 10 px strip. | Four lines span 42 px. The top-line C clef follows the bundled GABC sources. Six-pixel square puncta sit on their pitches with ledger lines and B-flat marks as needed. Playback scrolls by onset with two previous onsets in view when available. Gold marks the sounding note. [Playing](docs/screens/cantus-playing.png) · [Scrolled](docs/evidence/emu-salve-scrolled.png) |
| 2. SATB | Four narrow strips with unclear pitch and a stray glyph in bass. | A connected treble and bass grand staff shows the ensemble with opposed stems and offsets for shared positions. PRESETS gives each solo part a five-line staff with a matching clef. The bass clef and accidentals are drawn in pixels. [Ensemble](docs/evidence/emu-holy-god-all.png) · [Bass](docs/evidence/emu-holy-god-bass.png) |
| 3. Rosary | Flat loop close to the text and a hard-to-find light. | The loop went from about 168 × 39 px to 106 × 50 px. Beads are positioned by distance along the loop. Larger Our Father beads, a cross-marked medal and a pendant crucifix distinguish the prayer stations. The current station has a larger gold mark and halo. [Decade](docs/screens/rosarium-decade.png) · [Our Father](docs/screens/rosarium-our-father.png) |
| 4. Audio | Salve Regina peaked at −26.25 dBFS in firmware and −24.0 dBFS in the host. | Firmware peaks at −6.2 dBFS for Salve Regina, −5.8 for the whole hymn and −6.5 for each solo part. Miku-FM 0.9 factory playback peaked at −8.6 dBFS under the same emulator conditions. The new peaks are 2.1–2.8 dB above the reference. The host chant peaks at −3.9 dBFS. [Measurements](docs/evidence/README.md) |
| 5. Longer proof | Roughly 2 seconds of emulator audio. | The Salve Regina take is 50.06 s, with 48.11 s from the first note. The hymn and each of its four parts are 35.15 s, with 33.20 s from the first note. PCM passed clipping, discontinuity and pitch checks. Six OGGs accompany the WAV evidence. [Recordings and methods](docs/evidence/README.md) |
| 6. Installer | Required a local file. | The page fetches and checks the published package, then enables Install MISSA. The local file and V15 restore options remain available. Chromium verified auto-fetch, rejection of a tampered download, local file selection, rejection of a wrong stock file and the request for SysEx access. [Install page](site/install.html) · [SHA-256](site/missa.fwsc.sha256) |
| 7. Website | Screenshots and a guide. | Pages builds fm1-emu with the same package the installer downloads. The home page embeds the panel and includes screenshots and audio for the chant, hymn and solo parts. [Home page](site/index.html) · [Pages workflow](.github/workflows/pages.yml) |
| 8. Boot | Cream background and maroon lettering. | The package boots into the dark stone church with a violet rose window and gold MISSA title. [Boot capture](docs/evidence/emu-boot.png) |
| 9. Interior | Nearly invisible window and candle light, with flat jambs. | Liturgical glass casts light behind the date board. The altar has local amber candle light, and the arch and jambs have masonry joints, lit faces and recessed edges. [Missa](docs/evidence/emu-missa.png) |
| 10. Verification | Previous board and short render. | Regenerated 25 preview and 14 packaged-firmware captures and inspected each enlarged to 480 × 480. Added a sweep of every event cursor in every score and part. Rebuilt the package, reran checksums and smoke tests, and booted the package in both batch emulator paths. [Preview captures](docs/screens/) · [Runner evidence](docs/evidence/README.md) |

## Checks

- `make -C tests` passed 16 Python tests, C calendar, Rosary and music tests, 42 USCCB reference dates, 11 supplementary observance fixtures and generated-data checks.
- `make -C tools/preview` passed the date, Rosary, prayer and score sweeps with zero canvas cuts. Transport and saved-state restoration passed.
- `native/build.sh --host` passed the control, audio peak and save/reboot smoke. The compiler reports existing upstream warnings in `sense.c` and `plat_host.c`.
- `native/build.sh` built package `EFADD669` (`FM-1_6300`) without compiler warnings. All three build checksums passed. The identical site package passed its separate checksum.
- fm1-emu booted the final build in instruction-stepping and optimized modes with the documented emulator-side PLL initialization. The step runner recorded 248 DMA halves in its short playback test. [Device build](docs/evidence/device-build.txt) · [Runner log](docs/evidence/emulator-run.txt)

- The assembled Pages site passed local Chromium checks at 390 px and
  1080 px. The browser booted the published package, accepted SCL and
  PLAY input and produced an audio signal. Chromium's AudioWorklet stalled
  in this workspace, so the browser test exercised the buffered fallback
  using the same WASM processor. The primary AudioWorklet path still
  needs an end-to-end run. The site OGG played in Chromium.
  [Browser evidence](docs/evidence/browser-run.txt) · [Cantus in the page](docs/evidence/browser-cantus.png)

## Screen review

The four mode captures match the host renderer pixel for pixel in the
same states. The window and altar frontal convey liturgical colour. Gold on the score
and Rosary shows the current position. Stone bevels and local lighting
define the opening and altar. The site uses type, spacing and plain
headings to organize the panel, music and prayer content. The embedded
panel suppresses routine telemetry. Startup and error text appears when
needed. The symbols are limited to prayer objects and controls. The altar
scene is static.

| Device budget | Used | Available |
| --- | ---: | ---: |
| App flash | 145,972 B | 581,564 B |
| RAM code | 3,408 B | 32,768 B |
| RAM data and BSS | 27,924 B | 98,304 B |
| RAM pool | 69,124 B | 344,064 B |

The OTA loader is 13,739 B and the package is 616,895 B. Physical FM-1 flash,
V15 rescue, save/reboot and audio remain hardware acceptance checks. Pages
deployment awaits a workflow run. The 2029–2030 calendar projections await
the corresponding USCCB annual editions.

## Round 4

- **Cantus.** The four GABC scores carry Latin syllable timings. The
  gold dot holds through melismas and follows the text onto each new line.
  PLAY pauses and resumes the note and text positions together. SEQ steps
  to the next note or chord while paused. The keyboard exercise uses
  solfège. [Playing](docs/evidence/round4-chant.png) ·
  [Paused](docs/evidence/round4-chant-paused.png) ·
  [Stepped](docs/evidence/round4-chant-next-note.png)
- **Hymn.** The grand staff has a 14-pixel clear gap between the staves,
  opposed stems and separate horizontal offsets for simultaneous heads.
  The SATB generator accepts a syllabified verse transcription and aligns
  it to soprano note onsets. The Walworth text is pending a supplied
  transcription after the content filter blocked reproducing the verses.
  The source edition is *The Catholic Psalmist*, Dublin, 1858, p. 170.
  [Grand staff](docs/evidence/round4-hymn.png) · [Music source](docs/MUSIC.md)
- **Rosarium.** PLAY starts the selected prayer. The next press starts
  the next prayer. The gold dot follows the spoken words and the text
  pages with it. The loop is about 88 × 54 px, with evenly spaced beads,
  larger Our Father beads and a gold halo on the current station.
  [Beads](docs/evidence/round4-rosarium.png) ·
  [Spoken words](docs/evidence/round4-hail-mary.png)
- **Flash.** Seven 6 kHz mono IMA ADPCM recordings occupy 421,740 B.
  The Creed would require another 143,616 B, so its text is available
  without a recording. The app uses **578,616 B of 581,564 B** and leaves
  **2,948 B free**. [Bytes by prayer and voice credit](docs/AUDIO.md)
- **Evidence.** The packaged decade contains the Our Father, ten Hail
  Marys and Glory Be. It measured −19.0 LUFS and −8.6 dBFS true peak,
  with zero clipped samples and zero repeated nonzero DMA halves.
  [Listen](site/listen/rosarium-decade.ogg) ·
  [Recording method and captures](docs/evidence/README.md#round-4-rosarium)
- **Checks.** Existing Python and C tests, generated voice check,
  240 × 240 layout sweeps, host smoke with prayer audio, device build
  and SHA-256 checks, both fm1-emu runners and Chromium buffered
  playback passed. The host compiler reported the existing fm1-base
  warnings in `sense.c` and `plat_host.c`. Physical FM-1 playback and the
  browser’s primary AudioWorklet path still need a run.
  [Device build](docs/evidence/round4-device-build.txt) ·
  [Emulator](docs/evidence/round4-emulator-run.txt)
- **Screen review.** The dot and bead halo mark the current prayer or
  music position. The page uses prayer names and transport controls,
  and uses spacing and type to distinguish staff, text and controls.
  The preview checked caption bounds and arcs and all 240 × 240 staff
  windows. The site playback control sits with the other recordings.

## Round 5

| Review item | Result |
| --- | --- |
| 1. Reading marker | A filled, 5 px gold dot sits above the active syllable or word. The text under it turns gold. A short eased arc carries the dot to the next position on the same line. The dot holds through sustained notes and follows the caption to the next line. [Chant](docs/evidence/round5-chant.png) · [Mid-bounce](docs/screens/cantus-caption-arc.png) · [Spoken Creed](docs/evidence/round5-creed-playing.png) |
| 2. Chant spacing | Lyrics have a dedicated band below the chant staff and above the transport line. PLAY, pause and SEQ follow the same note clock. [Paused](docs/evidence/round5-chant-paused.png) · [Single step](docs/evidence/round5-chant-next-note.png) |
| 3. Hymn captions | The generator reads the supplied public-domain Walworth verse, aligns the syllables to soprano onsets and repeats the setting’s final couplet. The caption appears with the grand staff and in each solo view. [Grand staff](docs/evidence/round5-hymn.png) · [Source](docs/MUSIC.md) · [Credit](LICENSING.md) |
| 4. Prayer pages | Reading and spoken pages share a 20 px line height with up to four lines per page. [Our Father](docs/screens/rosarium-our-father-text.png) · [Creed](docs/evidence/round5-creed-page.png) |
| 5. Pendant | The medal, three Hail Mary beads, opening Our Father bead and crucifix share the loop’s centerline. [Rosary](docs/evidence/round5-rosarium.png) |
| 6. Voice pack | All eight prayers play at 4.5 kHz. The packer shortens measured quiet runs and shifts word timings with each cut. The pack is **417,384 B** and leaves **6,600 B** in application flash. [Bytes per prayer](docs/AUDIO.md) |

The 240 × 240 sweep covers every staff cursor, every ensemble caption
transition and every 20 ms playback update for all eight prayers. It
checks the 5 × 5 dot, its position at syllable onsets, the staff-to-lyric
and lyric-to-transport clearance, and zero canvas cuts. The design
review checked that gold communicates the reading and playback state,
plain labels name the music and prayer, spacing establishes hierarchy,
and the staff and Rosary symbols serve the current task.

- All 16 Python tests, C calendar, Rosary and music tests, generated data
  checks and host control, audio and save/reboot smoke passed. The host
  compiler reports the existing upstream warnings in `sense.c` and
  `plat_host.c`. Device build `FA763636` passed. All three build checksums
  and the site package’s separate checksum matched.
  [Device build](docs/evidence/round5-device-build.txt)
- Both fm1-emu modes booted the final package. The optimized runner
  recorded the full decade and a separate Creed take. The decade
  measured −17.3 LUFS and −8.6 dBFS true peak, with zero clipped samples
  and zero repeated nonzero DMA halves. The six synthesized music
  captures matched their prior WAVs byte for byte and passed the pitch
  and continuity checks. [Runner results](docs/evidence/round5-emulator-run.txt) ·
  [Listen to the decade](site/listen/rosarium-decade.ogg)
- Chromium at 390 and 1080 px passed the installer checks. The primary
  AudioWorklet and the buffered fallback each played Cantus and the
  Creed. The replacement decade OGG also played. I reviewed all 30
  preview captures and 20 packaged-firmware captures at 480 × 480,
  along with the host and browser screens.
  [Captures and browser results](docs/evidence/README.md#round-5)
- A transcription check on all eight firmware-decoded prayers scored
  88.9%–100% normalized word-sequence similarity with Whisper small.en.
  A second pass with large-v3 matched all normalized Creed tokens.
  Physical FM-1 listening, installation and recovery remain open.
  [Audio notes](docs/AUDIO.md)

## Round 6

- **Rosary loop.** The bead centers trace a 58 × 42 px ellipse, about
  1.38:1, with equal arc-length spacing before pixel rounding and an
  opening for the medal. Each decade starts at a larger Our Father bead.
  [First decade](docs/evidence/round6-decade.png) ·
  [Fifth decade](docs/evidence/round6-fifth-decade.png)
- **Clearance.** The pendant hangs on the medal’s centerline. The last
  painted row is 231 for the crucifix and 232 with its highlight,
  leaving eight and seven clear rows respectively on the 240 × 240
  display. The figure clears the prayer and mystery titles in all
  320 states. [Highlighted crucifix](docs/evidence/round6-crucifix.png)
- **Verification.** The preview swept all 80 positions in each of four
  mystery sets, checking title overlap, a six-row bottom margin and
  the rendered highlight at the expected station. The existing Python
  and C tests and generated-data checks passed. I reviewed all six changed
  preview captures and eight packaged-firmware captures at 480 × 480.
  Both fm1-emu runners reached the Rosarium bead screen.
  The UI checklist found that gold marks the current station, the
  existing prayer labels stay direct, and spacing separates the headings,
  beads and pendant. Build `2C9817E3` leaves 6,600 B of app flash.
  All build checksums and the site package checksum matched.
  Physical FM-1 verification remains open.
