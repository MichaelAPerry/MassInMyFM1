# MISSA handoff

## Now

- Round 6 is in the working tree on `feat/church-ui`. Rosarium uses a
  58 × 42 px loop with equal arc-length bead spacing and a centered
  pendant. The highlighted crucifix leaves seven clear rows. The
  preview sweeps all 320 bead screens. See [Round 6](REPORT-DONE.md#round-6).
- Round 5 is committed as `2cd2285`. Cantus and
  Rosarium use a 5 px gold dot and gold current text. Cantus has a
  separate lyric band and the supplied Walworth verse follows the
  soprano melody. Prayer pages share 20 px leading. The Rosary pendant
  hangs on the medal’s centerline.
- The round 5 build `FA763636` fits all eight prayers, including the Creed, in
  417,384 B at 4.5 kHz. The generator edits only measured quiet runs
  and remaps the timestamps. App flash has 6,600 B free.
- Tests, layout sweeps, host smoke, device build, all checksums and
  both emulator runners passed. The new decade is 217.327 s raw with
  −8.6 dBFS true peak. Chromium played the chant and Creed through
  AudioWorklet and the buffered fallback. The decoded prayers scored
  88.9%–100% in the automated transcript comparison. Physical FM-1
  verification remains open.
  [Round 5 report](REPORT-DONE.md#round-5) · [Evidence](docs/evidence/README.md#round-5)

## Round 4

- Round 4 is ready for review with the Walworth transcription still pending.
  The content filter blocked adding verses. `tools/parts_to_events.py`
  accepts `data/hymns/holy-god-verses.txt` for the 1858 text. The music
  source notes define the six-line, syllabified format and cite the edition.
- All four GABC scores carry timed Latin syllables. Cantus follows the
  audio clock, including pause and SEQ while paused. The hymn grand staff
  separates the two staves and uses opposed stems and spaced heads.
- Rosarium uses the provided AImee / Eleven v4 samples and word times.
  PLAY starts then advances, with manual bead pacing. The 6 kHz pack
  contains seven prayers in 421,740 B. The Creed remains readable and would
  require 143,616 B to include. The owner permits AI voices in MISSA.
- Package `18C0CAD3` leaves 2,948 B app flash. The site serves its checked
  copy and the full 215.5 s decade OGG. The raw emulator capture is 217.327 s
  with −8.6 dBFS true peak, zero clipped samples and zero repeated nonzero
  DMA halves. See [round 4 evidence](docs/evidence/README.md#round-4-rosarium).
- Tests, preview layout sweep, host smoke, device package and checksums,
  both emulator modes and Chromium buffered playback passed. The physical
  FM-1 and AudioWorklet checks remain open. Working tree only.

## Round 3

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
