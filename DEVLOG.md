# Development log

## 2026-12-11 · Church UI review and firmware build

- Codex continued the existing native build script, Marian transcriptions and
  calendar research. The review redrew the stone arch and window, set the
  prayer titles above the rosary, gave each voice in the hymn a staff and
  moved Cantus transport information to a single line.
- The preview now measures text from the actual rasterized glyphs and checks
  every capture against figures, other text, and an inset from the arch and
  screen boundaries. Each PNG was reviewed at the device’s native 240×240.
- The U.S. calendar uses compact, reproducible source snapshots and fixes
  national-table differences found in the published 2026–2028 editions.
  Rosarium reads traditional prayers from data derived from `app/words.tsv`.
- The packaged firmware exposed an emulator startup difference in audio PLL
  readback. The workaround lives in the emulator harness and the firmware
  retains upstream’s hardware clock validation.
- Added a local-package browser updater, a Pages workflow, guides and
  attribution. Measured the host output and checked the site in Chromium
  at phone and desktop widths. See [REPORT-DONE](REPORT-DONE.md).

## 2026-12-11 · Review round 3

- Codex applied the owner's ten-item review in the working tree. The score
  renderer uses clefs, diatonic pitch and ledger lines. The score sweep
  exposed a source label collision at the highest chant pitch and covers
  that position after the layout adjustment.
- Measured Miku-FM 0.9 and MISSA through the same fm1-emu recording path.
  Adjusted gain for solo and ensemble playback and reran the long firmware
  recordings and the site OGGs. The sustained MISSA tones measure higher
  in LUFS, with peaks within 2.8 dB of Miku-FM.
- The site uses a checked package for both Web MIDI installation and the
  browser emulator. Build, audio and capture evidence are in the
  [round 3 report](REPORT-DONE.md).
