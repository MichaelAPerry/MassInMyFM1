# MISSA preview

Run `make -C tools/preview` from the repository root on Linux. The C harness
uses the same app entry points as the device. It scripts buttons, encoders and
audio blocks, then passes RGB frames to the Python 3 standard-library PNG
writer. The PNGs land in `docs/screens/`. Neither a firmware checkout nor
Pillow is needed to run the preview.

The stub signatures, input constants, RGB565 format and 240×144 canvas budget
match [fm1-base at 146c05c](https://github.com/charlesvestal/fm1-base/tree/146c05cbfff401566e0d139177ea7a2c774a7b0a).
The relevant files are `include/plat.h`, `lib/touch.h`, `device/lcd.c`,
`device/gfx.c` and `tools/gen_font.py`. The preview uses math functions from
the host C library and keeps settings in memory for the duration of the run.

`barlow.h` contains XS, B and L, generated from upstream's Barlow Semi
Condensed TTFs by selecting those entries in `gen_font.py` and setting
`FM1_FONT_TRIM=1`. XS is 12 px (15 px line height), and B is 15 px (16 px line
height), and L is 31 px (32 px line height). The trimmed glyphs keep the upstream advances and pixel coverage.
[Font license](Barlow-OFL.txt)

Before writing each capture, the harness checks the bounds of unclipped
text pixels against every other text box, each figure’s drawing bounds,
and a five-pixel inset from the screen and inner arch. The arch is also
the background. Its geometry supplies the inset instead of a collision
box. The harness repeats layout checks across all table dates and options
and through all four mystery sets and prayer pages. The Today sweep checks
weekday, date and observance layout over the same calendar. Run
`make -C tools/preview test-date` for the settings and date-control unit tests.
