# Licensing

| Component | Terms and attribution |
| --- | --- |
| MISSA application, original artwork code and project tools | MIT. [LICENSE](LICENSE). |
| fm1-base and felucca-bsp device and loader sources | MPL-2.0. Rebuild with the pinned source and the local patch in [native](native/). [Upstream notices and attribution](https://github.com/charlesvestal/fm1-base/blob/146c05cbfff401566e0d139177ea7a2c774a7b0a/LICENSING.md). |
| JieLi AC79 SDK package inputs `uboot.boot`, `cfg_tool.bin`, `eq_cfg_hw.bin` | Apache-2.0, supplied by the SDK at build time. See the upstream attribution above. |
| Browser installer and vendored Web MIDI modules | GPL-3.0-only. Felucca by Leo Kuroshita (@kurogedelic), Hügelton Instruments. `fm1ota.js` and `fm1pkg.js` came via MIKU-FM1 from [Felucca revision 7435517](https://github.com/hugelton/Felucca/tree/743551712c36b3984392eea1dbe13a309907e17a/web). |
| Barlow font and preview raster subset | SIL OFL 1.1, the Barlow Project Authors. [OFL text](tools/preview/Barlow-OFL.txt). |
| Chant transcriptions and hymn event data | CC0 transcriptions or public-domain music data, as detailed in [MUSIC.md](docs/MUSIC.md). |
| English hymn lyrics | Clarence A. Walworth, verse 1 of “Holy God, We Praise Thy Name,” *The Catholic Psalmist*, Dublin, 1858, p. 170. Public domain. [Source transcription](data/hymns/holy-god-walworth-1858-verse1.txt). |
| Rosarium voice assets | Voice: ElevenLabs (AImee, Eleven v4). Generated December 11, 2026, on Michael Perry’s account. The voice assets include the source MP3s, the firmware sample pack and the decade recording. [Audio notes](docs/AUDIO.md). |
| IMA ADPCM encoder and decoder | MIT, copyright 2026 Michael Perry. Adapted from [MPFM1](https://github.com/MichaelAPerry/MPFM1). [License](LICENSES/MPFM1-MIT.txt). |
| Prayer texts | Traditional public-domain wording and a rendering of the 1917 Fátima prayer. [PRAYERS.md](docs/PRAYERS.md). |
| Browser emulator and evidence patches | MIT. The site builds and includes Joakim Eriksson’s [fm1-emu](https://github.com/joakimeriksson/fm1-emu). [License](LICENSES/fm1-emu-MIT.txt). |
| Calendar data | Names, civil dates, ranks and colours derived from the Liturgical Calendar API (Apache-2.0) and compared with official listings. [RESEARCH-CALENDAR.md](docs/RESEARCH-CALENDAR.md). |

Full texts for MPL-2.0, Apache-2.0, GPL-3.0 and CC0 are in
[LICENSES](LICENSES/). The stock V15 package is obtained separately
from its vendor.

## Scripture and lectionary references

Lectio uses the public-domain *Douay-Rheims Bible*, Bishop Challoner’s
revision, from Project Gutenberg eBook #1581, transcribed by Dennis McCarthy
and Tad Book. [Project Gutenberg #1581](https://www.gutenberg.org/ebooks/1581)

Reading references are factual book, chapter and verse citations drawn from
Felix Just, S.J.’s *Catholic Lectionary Website*. Scripture prose in Lectio
comes from the Douay-Rheims. [Catholic Lectionary Website](https://catholic-resources.org/Lectionary/) · [Source notes](data/lectionary/SOURCES.md)
