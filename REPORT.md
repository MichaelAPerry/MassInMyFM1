# MISSA research report

## Verified

- The USCCB annual PDFs supplied all 42 dates in the fixture across civil years 2026–2028, counting both forms of Ascension. The calendar notes confirm that Boston, Hartford, New York, Omaha and Philadelphia keep Thursday. The report documents transfers, precedence and the Saturday/Monday rule, including the Holy See's 2025 clarification on an occasional transfer of a day of obligation. [Calendar research](docs/RESEARCH-CALENDAR.md)
- GregoBase identifies the scores and releases its transcriptions under CC0. The repertoire list identifies Mass VIII, four traditional Marian antiphons and three public-domain hymn tunes, with score-level provenance and exclusions for modern rights. [Repertoire research](docs/RESEARCH-REPERTOIRE.md)
- The fm1-base check used upstream main at `146c05cbfff401566e0d139177ea7a2c774a7b0a`. The seven callbacks, three input calls, 240×240 LCD and persistence calls in BUILD.md all match the source. Upstream documents additional optional hooks, storage functions, setup paths and release metadata requirements. [FM1 build research](docs/RESEARCH-FM1BASE.md)

## Changed

- The Python calendar now recognizes the sourced observances, applies the selected transfers, and uses the Baptism of the Lord as the last day of Christmas Time. `observance()` defaults to Ascension Sunday and accepts `ascension_thursday=True`. The St. Joseph Holy Week calculation follows the documented 2008 U.S. precedent. Province lookup, obligation flags, full daily precedence and local propers remain outside the reference engine. No device code, score assets or dependencies were changed.
- The fixture records a USCCB PDF and page for each date. Tests also cover the 2024 Monday Baptism and transfer dates, and the 2008 Holy Week and Easter Octave precedents.

## UNVERIFIED

- Exact carryover of all chant notes and editorial markings from early public-domain printings, Salve Regina pitch-by-pitch fidelity and rhythm, and the app's GROSSER GOTT SATB match to the 1869 print edition. The copyright status of later printed chant editions as complete editions remains unverified.
- The current upstream host build stopped at font generation with `ModuleNotFoundError: No module named 'PIL'`. The simulator smoke test could therefore not run against this revision. Native firmware compilation, `.fwsc` packaging and physical FM-1 operation remain unverified.

## Tests

Both existing C unit binaries exited successfully. Both existing score compiler checks passed and reported 145 Salve Regina notes over 5,776 ticks and 270 GROSSER GOTT notes over 9,216 ticks.

`python3 -m unittest discover -s tests -v`

```text
test_advent (test_logic.CalendarTests) ... ok
test_all_saints (test_logic.CalendarTests) ... ok
test_christmas (test_logic.CalendarTests) ... ok
test_cycle (test_logic.CalendarTests) ... ok
test_easter (test_logic.CalendarTests) ... ok
test_five_decades (test_logic.RosaryTests) ... ok
test_mysteries (test_logic.RosaryTests) ... ok
test_navigation (test_logic.RosaryTests) ... ok
test_bad_meter_fails (test_scores.ScoreTests) ... ok
test_harmony_parts_independent (test_scores.ScoreTests) ... ok
test_salb_chant_only_single_part (test_scores.ScoreTests) ... ok
test_salve_source (test_scores.ScoreTests) ... ok
test_satb_metadata_and_duration (test_scores.ScoreTests) ... ok
test_published_dates (test_usccb_dates.USCCBDatesTests) ... ok
test_transferred_solemnities_leave_original_date (test_usccb_dates.USCCBDatesTests) ... ok
test_transfers_and_christmas_boundary (test_usccb_dates.USCCBDatesTests) ... ok

----------------------------------------------------------------------
Ran 16 tests in 0.014s

OK
```
