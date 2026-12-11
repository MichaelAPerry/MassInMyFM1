# MISSA review round 3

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
