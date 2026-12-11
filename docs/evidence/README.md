# MISSA verification evidence

## Audio

The two ten-second WAVs come from the same score engine used on hardware,
recorded by the fm1-base host audio path at 44.1 kHz stereo. Both use
Organ at 100 bpm. [Capture script](host-audio.script)

| Score | Integrated loudness | True peak | Clipped samples |
| --- | ---: | ---: | ---: |
| [Salve Regina](salve-regina.wav) | −26.8 LUFS | −24.0 dBFS | 0 |
| [Holy God, We Praise Thy Name](holy-god.wav) | −19.2 LUFS | −12.3 dBFS | 0 |

FFmpeg’s EBU R128 filter measured loudness and true peak. A PCM check found
maximum second differences of 39 and 24 PCM counts, respectively, on
the 16-bit recordings. There were no repeated, nonzero adjacent 256-frame
blocks. Pitch checks at 0.09, 0.29, 0.49 and 0.69 s recovered MIDI 65, 69,
72 and 74 in Salve Regina. These correspond to 32 ticks (200 ms) per note
at 100 bpm. The hymn’s bass matched MIDI 53, 48, 45 and 46 around the
score transitions at 2.4, 3.0 and 3.6 seconds. The chant’s single voice
is audibly quieter than the four-part hymn.

## Packaged firmware in fm1-emu

fm1-emu 0.4.0 (`9de1ef053a3c`) boots and draws the screen unmodified.
Its default boot state supplied zero for the audio PLL configuration.
fm1-base’s checked I2S initialization requires the stock PLL values, so this
run produced zero audio DMA blocks. The evidence runner seeds the two
stock values in the emulator’s register storage before entering the app.
The package is identical to the one built for the device and retains the
hardware clock check. [Emulator-side patch](emulator-stock-pll.patch)

Apply the included patch to a separate copy of fm1-emu at that revision,
then build the batch runner with `cargo build --release -p fm1-emu`.
Run from an output directory with a `work/` subdirectory.

```sh
fm1-emu --fwsc /path/to/build/missa.fwsc --ms 2230 \
  --keys '540:SCL,820:SCL,1090:PLAY,1810:SCL,2020:PLAY' \
  --snap 530,790,1050,1700,2180 --wav salve-regina.wav
```

The shorter emulator WAV includes startup silence followed by score output.
The ten-second WAVs above are the host sound checks. Physical output,
noise floor, USB updating and V15 recovery await the owner’s hardware test.

The final run recorded 357 audio halves and 91,392 frames at 44.1 kHz.
Salve Regina audio starts about 0.95 s into the WAV, peaks at −26.25 dBFS,
and contains zero repeated adjacent nonzero half-buffers.
[Emulator WAV](emu-salve-regina.wav) · [Runner log](emulator-run.txt) · [Unmodified runner audio log](emulator-stock-audio.txt)

| Capture | Evidence |
| --- | --- |
| Missa | [700 ms, unmodified runner](emu-missa.png) |
| Calendarium | [790 ms](emu-calendarium.png) |
| Cantus | [1050 ms](emu-cantus.png) |
| Salve Regina playing | [1700 ms](emu-salve-playing.png) |
| Sounding note lit | [1440 ms](emu-salve-note-lit.png), same input script through PLAY |
| Rosarium | [2180 ms](emu-rosarium.png) |

All four mode captures match the upstream host renderer pixel for pixel
when compared in the same states. [Host display script](host-display.script)
