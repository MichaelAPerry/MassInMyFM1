# MISSA handoff

## Now

- Review round 3 is in the working tree on `feat/church-ui`. See
  [REPORT-DONE.md](REPORT-DONE.md) for the ten before/after items and checks.
  The reviewer asked for working-tree changes only, with no push or tag.
- Cantus now has a four-line C-clef chant staff, a treble/bass grand staff
  for the hymn and part-specific five-line views. The preview checks every
  event cursor for every score and part alongside the 2026–2030 calendar
  and Rosary sweeps. Keep the board at 96 scanlines and the body at 144 for
  the fm1-base canvas budget.
- Boot shares the church art. Rosarium has an evenly spaced taller loop,
  distinct medal and crucifix, and a brighter current-bead halo.
- The checked device package is `EFADD669`. The same bytes and SHA-256
  are in `site/`. The installer fetches and checks those bytes, with local
  MISSA and official V15 options. Pages builds the pinned browser emulator
  with stock audio PLL readback in the emulated boot state.
- Chromium's AudioWorklet stalled in this environment. The site falls
  back to buffered Web Audio using the same WASM processor. Verified boot,
  panel input and output audio through that fallback. A native worklet
  run remains open.
- Evidence includes a full 75 bpm Salve Regina take and 33.2 s of the
  100 bpm hymn in ensemble and solo modes. Peaks are 2.1–2.8 dB above the
  Miku-FM 0.9 reference. See the capture script and PCM checker under
  [docs/evidence](docs/evidence/README.md).
- Physical installation, V15 recovery, reboot persistence and listening
  still need hardware. Pages deploys from main or manual dispatch after
  Pages is enabled. Calendar scope remains national U.S. Sunday Ascension,
  and 2029–2030 projections await their published USCCB editions.
