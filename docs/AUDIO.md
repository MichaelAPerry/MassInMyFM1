# Audio

Cantus plays the score through the organ, choir or bell synthesizer.
Rosarium plays sampled speech from the selected bead. The gold dot follows
the chant syllable or prayer word. The FM-1 mixes both through its existing
master volume.

Voice: ElevenLabs (AImee, Eleven v4)

Michael Perry generated the eight prayer recordings on his account on
December 11, 2026. The voice is AImee – Tranquil ASMR and Meditation.
The source MP3s and Whisper large-v3 word timestamps are in
[data/voice](../data/voice/). The words come from [words.tsv](../app/words.tsv).
The packer verifies the supplied alignment against the prayer text and uses
the prayerbook's spelling, case and punctuation on screen.

## Device pack

The packer band-limits the mono signal before resampling to 6 kHz. It trims
quiet ends while preserving speech, moves word timestamps by the leading
trim, compresses the voice dynamics, sets the PCM peak to about −6.2 dBFS
and fades both ends. Data uses the
MPFM1 IMA ADPCM block format. Each 132-byte block has a four-byte initial
decoder state and 256 four-bit samples. Firmware reads one block at a time
from flash and interpolates to 44.1 kHz in the audio callback. It decodes
at most one source sample per output frame and uses no file I/O or dynamic
allocation in playback.

| Prayer | Trimmed duration | ADPCM bytes in the app |
| --- | ---: | ---: |
| Sign of the Cross | 5.43 s | 16,896 |
| Our Father | 24.40 s | 75,504 |
| Hail Mary | 17.35 s | 53,724 |
| Glory Be | 12.05 s | 37,356 |
| Fatima Prayer | 11.24 s | 34,848 |
| Apostles’ Creed | 46.39 s | 0 (143,616 required) |
| Hail Holy Queen | 40.04 s | 123,948 |
| Concluding prayer | 25.65 s | 79,464 |
| **Total packed** | **136.16 s** | **421,740** |

At 6 kHz, all eight would use 565,356 bytes before the application and
word timings. The Creed did not fit after the six higher-priority
recordings. The concluding prayer fit in the remaining space. The Creed
and the announcement of each mystery are available to read.

Run `python3 -B tools/voice_to_header.py` to regenerate the pack. Pass
`--check` to compare a fresh conversion against the checked-in header.
See the [packaged decade capture](evidence/README.md#round-4-rosarium).
