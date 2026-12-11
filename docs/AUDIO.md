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

The packer band-limits the mono signal before resampling to 4.5 kHz.
It trims quiet ends and shortens measured quiet runs between words.
The same cuts shift the word timestamps. It compresses the voice
dynamics, sets the PCM peak to about −6.2 dBFS and fades both ends.
Data uses the MPFM1 IMA ADPCM block format. Each 132-byte block has a four-byte initial
decoder state and 256 four-bit samples. Firmware reads one block at a time
from flash and interpolates to 44.1 kHz in the audio callback. It decodes
at most one source sample per output frame and uses no file I/O or dynamic
allocation in playback.

| Prayer | Trimmed duration | ADPCM bytes in the app |
| --- | ---: | ---: |
| Sign of the Cross | 5.290 s | 12,276 |
| Our Father | 24.209 s | 56,232 |
| Hail Mary | 16.849 s | 39,204 |
| Glory Be | 11.840 s | 27,588 |
| Fatima Prayer | 11.220 s | 26,136 |
| Apostles’ Creed | 45.448 s | 105,468 |
| Hail Holy Queen | 39.279 s | 91,212 |
| Concluding prayer | 25.530 s | 59,268 |
| **Total** | **179.665 s** | **417,384** |

All eight recordings fit. The app uses 574,964 B of its 581,564 B
flash slot, leaving 6,600 B free. The mystery announcements are available
to read.

As an intelligibility check, Whisper small.en transcribed all eight clips
after decoding them with the firmware’s playback code. The normalized
word-sequence similarity to the supplied timings ranged from 88.9% to
100%, with the Creed at 92.8%. Whisper large-v3 matched all normalized
Creed tokens in a second pass. These scores measure transcription
agreement. A separate emulator capture verified that the complete Creed
played.

Run `python3 -B tools/voice_to_header.py` to regenerate the pack. Pass
`--check` to compare a fresh conversion against the checked-in header.
See the [packaged decade capture](evidence/README.md#round-5).
