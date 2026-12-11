# MISSA verification evidence

The review 3 package identified itself as `FM-1_6300`, build `EFADD669`.
The device build, site installer and emulator used SHA-256
`7dde3965e4e024041bf1341f3da2a4e89e6b91d4a6860b116caaf1522aa61829`.
[Round 3 device build](device-build.txt)

## Audio

These are stereo PCM recordings from the packaged firmware at the emulator's
default master setting. Salve Regina is a complete 75 bpm take. The 100 bpm
hymn excerpts cover 33.2 seconds of playback each. The WAVs keep the leading
silence from device startup. The site OGGs trim 1.9 seconds of that silence
and fade the final 50 ms of each hymn excerpt.

| Take | WAV duration | Integrated loudness | True peak | Verified note onsets |
| --- | ---: | ---: | ---: | ---: |
| [Salve Regina](emu-salve-regina.wav) | 50.06 s | −8.8 LUFS | −6.2 dBFS | 145 |
| [Holy God, all parts](emu-holy-god-all.wav) | 35.15 s | −12.9 LUFS | −5.8 dBFS | 4-part waveform comparison |
| [Soprano](emu-holy-god-soprano.wav) | 35.15 s | −8.1 LUFS | −6.5 dBFS | 44 |
| [Alto](emu-holy-god-alto.wav) | 35.15 s | −8.8 LUFS | −6.5 dBFS | 40 |
| [Tenor](emu-holy-god-tenor.wav) | 35.15 s | −8.3 LUFS | −6.5 dBFS | 38 |
| [Bass](emu-holy-god-bass.wav) | 35.15 s | −8.7 LUFS | −6.5 dBFS | 43 |
| Miku-FM 0.9 factory playback | 50.05 s | −18.3 LUFS | −8.6 dBFS | Reference peak |

FFmpeg's EBU R128 filter measured true peak and integrated loudness using
`-af ebur128=peak=true:framelog=verbose`. Miku-FM used the same runner,
50.2-second schedule and PLAY at 2.1 seconds. Its package SHA-256 was
`2b26a30b46fda4ed7aa7e1b13f33e93d9c822d6d33b39cbeb2d5375e638321b1`.
The MISSA peak difference is 2.1–2.8 dB. Its sustained tones register higher
in integrated loudness than Miku-FM's factory arrangement.

All six MISSA WAVs have zero clipped samples and zero repeated nonzero
256-frame DMA halves. Second differences peak at 310 PCM counts on the
chant and 62–158 on the hymn captures, consistent with the waveform
curvature and without sample discontinuities above the check threshold.
The pitch tests use settled zero crossings from every captured solo note
and match the generated score within 0.02 cents. The four-part recording
correlates at 0.99939 with the aligned sum of the verified solo takes.
[PCM and pitch checker](check_audio.py) · [Site OGG files](../../site/listen/)

The host rerenders peak at −3.9 dBFS for [Salve Regina](salve-regina.wav)
and −3.5 dBFS for [Holy God](holy-god.wav). The host script sets its master
to full scale. [Host capture script](host-audio.script)

## Packaged firmware in fm1-emu

Use fm1-emu revision `9de1ef053a3c4bf56f16f05b5f0de193f4608a1d` in
a separate checkout. Apply [the capture patch](emulator-capture.patch)
and build it with `cargo build --release --locked -p fm1-emu`. The patch
adds the stock FM-1 audio PLL values at emulator boot and makes the
upstream optimized execution loop available for long batch captures.
It leaves the package bytes intact. The capture script runs the four solo
parts via the same panel controls that select them on the FM-1.

```sh
docs/evidence/capture.sh /path/to/fm1-emu/target/release/fm1-emu
python3 docs/evidence/check_audio.py
```

[Runner log](emulator-run.txt)

| Capture | Evidence |
| --- | --- |
| Boot and Missa | [Boot splash](emu-boot.png) · [Missa](emu-missa.png) |
| Calendarium | [Calendar](emu-calendarium.png) |
| Cantus | [Stopped](emu-cantus.png) · [Gold sounding note](emu-salve-note-lit.png) · [Rest between phrases](emu-salve-playing.png) · [Scrolled window](emu-salve-scrolled.png) |
| Holy God | [All parts](emu-holy-god-all.png) · [Soprano](emu-holy-god-soprano.png) · [Alto](emu-holy-god-alto.png) · [Tenor](emu-holy-god-tenor.png) · [Bass](emu-holy-god-bass.png) |
| Rosarium | [Creed and crucifix](emu-rosarium.png) · [Decade bead](emu-rosary-bead.png) |

## Browser

The local Pages build ran the packaged WASM firmware in headless Chromium.
The buffered fallback handled playback when AudioWorklet initialization
stalled. The browser accepted SCL and PLAY and produced a measurable Cantus
signal. Chromium also played the site OGG independently.
[Browser Missa](browser-missa.png) · [Browser Cantus](browser-cantus.png) · [Browser checks](browser-run.txt)

Physical audio, USB updating and V15 recovery await a hardware test.

## Round 4 Rosarium

Build `18C0CAD3` (`FM-1_6300`) supplied all the captures below and the
site installer. The optimized fm1-emu runner pressed PLAY twelve times
on the package, starting on the first Our Father. It recorded 217.327 s
at 44.1 kHz. The site OGG trims 1.8 s of startup silence and folds the
identical channels to mono. [Full decade](../../site/listen/rosarium-decade.ogg) ·
[Package checksum](../../site/missa.fwsc.sha256) · [Build log](round4-device-build.txt)

The decade measured −19.0 LUFS integrated and −8.6 dBFS true peak.
The PCM check verified the order, minimum duration and quiet gap between
all twelve prayers, and compared 16 seconds of all ten Hail Marys
sample for sample. There were zero clipped samples and zero repeated
nonzero 256-frame DMA halves. The maximum adjacent-sample change was
2,261 counts. The instruction-stepping smoke booted the same package
and captured 386 DMA halves. [Runner and checker output](round4-emulator-run.txt)

```sh
docs/evidence/capture-decade.sh /path/to/patched/fm1-emu
python3 docs/evidence/check_decade.py build/emu/round4-decade/decade.wav
```

| Capture | Screen |
| --- | --- |
| Rosary loop and lit Our Father bead | [Rosarium](round4-rosarium.png) |
| Word-following over a decade | [Our Father](round4-our-father.png) · [Hail Mary](round4-hail-mary.png) · [Glory Be](round4-glory-be.png) |
| Cantus transport | [Playing](round4-chant.png) · [Paused](round4-chant-paused.png) · [After SEQ](round4-chant-next-note.png) |
| Four-part hymn | [Grand staff](round4-hymn.png) |

## Round 5

Device build `FA763636` (`FM-1_6300`) supplied the captures below and
the site installer. The package SHA-256 is
`c12dce3d29a126193ce22ef36343b63db4206a1ce168047ca18c286de473f8ec`.
[Build log](round5-device-build.txt) · [Package checksum](../../site/missa.fwsc.sha256)

| Capture | Screen |
| --- | --- |
| Modes and boot | [Boot](round5-boot.png) · [Missa](round5-missa.png) · [Calendarium](round5-calendarium.png) · [Cantus](round5-cantus.png) |
| Chant transport | [Playing](round5-chant.png) · [Paused](round5-chant-paused.png) · [After SEQ](round5-chant-next-note.png) · [Scrolled](round5-chant-scrolled.png) |
| Hymn text and notation | [Grand staff](round5-hymn.png) · [Soprano](round5-soprano.png) · [Alto](round5-alto.png) · [Tenor](round5-tenor.png) · [Bass](round5-bass.png) |
| Rosary and decade | [Loop and pendant](round5-rosarium.png) · [Our Father](round5-our-father.png) · [Hail Mary](round5-hail-mary.png) · [Glory Be](round5-glory-be.png) |
| Apostles’ Creed | [Reading](round5-creed-page.png) · [Spoken](round5-creed-playing.png) · [Later page](round5-creed-later.png) |
| Chromium AudioWorklet | [Cantus](round5-browser-cantus.png) · [Creed](round5-browser-creed.png) |

The six recorded chant and hymn takes match the round 3 WAVs byte for
byte. The pitch, peak and continuity checks passed on the fresh captures.
A separate 49-second Creed take from the new package confirmed 45.347
seconds of speech above the silence threshold, zero clipping and no
adjacent-sample change above the continuity threshold.

```sh
docs/evidence/capture-decade.sh /path/to/patched/fm1-emu build/emu/r5-decade
python3 docs/evidence/check_decade.py build/emu/r5-decade/decade.wav
```

The decade contains the Our Father, ten Hail Marys and Glory Be.
The runner returned to the beads between caption snapshots. The raw
capture is 217.327 seconds, −17.3 LUFS integrated and −8.6 dBFS true
peak. The PCM check passed prayer order, durations, quiet gaps and
16 seconds of sample-for-sample comparison across the ten Hail Mary
takes. It found zero clipped samples and zero repeated nonzero DMA
halves. The site OGG trims 1.8 seconds of startup and folds the identical
channels to mono. [Decade recording](../../site/listen/rosarium-decade.ogg) ·
[Emulator and PCM checks](round5-emulator-run.txt)

Chromium verified the site package and played the chant and Creed through
the primary AudioWorklet. A second run forced the buffered fallback
and played both again. The site decade OGG played in both runs.
[Browser checks](round5-browser-run.txt)
