# MISSA handoff

## Now

- The church UI review and release-readiness work are in the working tree
  on `feat/church-ui`, based on `c80e55b`. Review [REPORT-DONE.md](REPORT-DONE.md)
  for checks, artifacts and open hardware work.
- Regenerate the 25 captures with `make -C tools/preview`. The checker
  measures text and figure bounds, runs all 2026–2030 date choices and
  sweeps mystery and prayer layouts. Keep the board at 96 scanlines and
  the mode at 144 for the fm1-base canvas budget.
- The native toolchain build uses pinned fm1-base and retains the staged
  build, SDK source PDF/JSON files and evidence under `build/`. Reduced
  calendar input snapshots are in `data/calendar/`. Use Sunday Ascension.
  Compare the 2029–2030 projections with the annual USCCB editions as
  they are published. Civil date remains manual.
- The host smoke reboots through the store path. The standalone preview
  also verifies restored date, score, tempo, mystery and Rosary position.
  Device audio uses the upstream PLL check. fm1-emu 0.4 needs the documented
  boot-register seed to produce I2S audio from this app version. Final
  package `C159DA5C` played Salve Regina with that seed. All four mode
  captures matched the upstream host renderer in equivalent states.
- The browser updater takes a local MISSA package and validates stock V15
  for the restore path. Pages deploys from `main` or manual run after the
  owner enables Pages for the repository. Physical install, V15 rescue
  and listening still need the owner's FM-1.
