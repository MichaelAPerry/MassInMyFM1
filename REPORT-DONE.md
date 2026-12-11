# MISSA verification report

| Brief item | Result and evidence |
| --- | --- |
| 1. Real firmware | `native/build.sh` built `build/missa.fwsc`, `missa-app.bin`, `firmware.json` and `SHA256SUMS` from pinned fm1-base with JieLi. No device compile warnings. All three checksum entries passed. [Build output](docs/evidence/device-build.txt) |
| 2. FM-1 emulator | Packaged firmware reached all four modes. The documented emulator-only PLL seed enabled I2S output. [Emulator captures, WAV and command](docs/evidence/README.md) |
| 3. Sound | Ten-second host renders and a short packaged-firmware Salve Regina render. Both host tracks passed the clipping, discontinuity and pitch checks. Chant peaks at −24.0 dBFS and hymn at −12.3 dBFS. [Audio results](docs/evidence/README.md) |
| 4. Prayerbook and saving | 2026–2030 U.S. national table, four sets of five mysteries, traditional prayers, five sacred scores, seasonal selection and persisted settings. November 3, 2026 shows Saint Martin de Porres as an optional memorial. The preview and upstream host exercise restoration after reboot. [Calendar sources](docs/RESEARCH-CALENDAR.md) · [Prayer sources](docs/PRAYERS.md) · [Score sources](docs/MUSIC.md) |
| 5. Install | Local-package Web MIDI installer with Felucca’s modules, stock V15 hash validation and documented USB rescue. Chromium exercised selection, a damaged package, a wrong stock file and permission failure. [Installer](site/install.html) · [Install guide](docs/INSTALL.md) |
| 6. Documentation | [README](README.md) · [Manual](docs/MANUAL.md) · [Controls](docs/CONTROLS.md) · [Dev log](DEVLOG.md) · [Licensing](LICENSING.md) |
| 7. Pages | [Site](site/index.html), [guide](site/guide.html), and [Pages workflow](.github/workflows/pages.yml). Inspected all three pages in Chromium at 390 px and 1080 px. Deploys on main or manual dispatch after Pages is enabled. |
| 8. CI | [Host build and smoke](.github/workflows/host.yml), [reference and layout checks](.github/workflows/tests.yml), and [manual device build](.github/workflows/device.yml) using vendor inputs fetched by the pinned upstream setup script. Local verification completed. GitHub Actions execution awaits the branch being published. |
| 9. Owner acceptance | Physical flash, USB updater and V15 rescue, reboot save validation and listening are still open. The 2029–2030 annual calendars await publication for independent verification. |

## Device budget

| Region | Used | Budget |
| --- | ---: | ---: |
| App flash image | 144,884 B | 581,564 B |
| RAM code | 3,408 B | 32,768 B |
| RAM data and BSS | 27,924 B | 98,304 B |
| RAM pool allocation | 69,124 B | 344,064 B |

The OTA loader is 13,739 B and the complete `.fwsc` is 616,895 B.
The app image includes 436,680 B of free space within its slot budget.
The host-only compilation reports upstream warnings in `sense.c` and
`plat_host.c`. The build, scripted smoke and playback checks passed.

## Church UI review

All 25 host PNGs were regenerated and inspected at 240×240. The layout
check runs on every capture, all 1,826 date displays and their alternatives,
and every Rosary mystery and prayer state. It checks actual text raster
bounds against other text, figure bounds and a five-pixel inset. The hymn
shows four staves, Cantus has a single status line, and Luminous and
Sorrowful captures show a lit bead with the text above the loop.
[Capture directory](docs/screens/) · [Preview test code](tools/preview/preview.c)

The church and Pages pass the owner’s UI checklist. Liturgical colour
motivates glass and vestments, and gold marks the playing note or current
bead. The pages use no decorative eyebrow labels or telemetry badges.
Text identifies modes, actions and devotional content. Whitespace and type
organize the layout. Icons and figures have a liturgical or playback role.

## Checks run

- `make -C tests` passed 16 Python tests, the C calendar, Rosary and music tests,
  42 original USCCB dates, 11 supplementary observance fixtures and the
  generated score and text checks.
- `make -C tools/preview` passed the layout sweeps, transport and reboot restore
  checks, with zero canvas cuts.
- `native/build.sh --host` and `tests/host-smoke.txt` passed, including three
  audio peak assertions and a store write followed by reboot.
- `native/build.sh` and `(cd build && sha256sum -c SHA256SUMS)` passed on the
  installed JieLi toolchain.
