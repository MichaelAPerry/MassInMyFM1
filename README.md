# MISSA

A Roman Catholic musical prayerbook for the M-VAVE FM-1. Follow the
liturgical calendar, pray the Rosary at your own pace, or play one of
the Marian antiphons and a four-part hymn.

<p>
<img src="docs/screens/missa.png" width="200" alt="Altar beneath the violet rose window">
<img src="docs/screens/calendarium.png" width="200" alt="Saint Martin de Porres in Calendarium">
<img src="docs/screens/cantus-hymn.png" width="200" alt="Treble and bass staves for Holy God, We Praise Thy Name">
<img src="docs/screens/rosarium-decade.png" width="200" alt="The first Luminous Mystery with its current bead lit">
</p>

**Development status.** The JieLi build produces an installable firmware
package. The package runs in the FM-1 emulator with a documented audio
PLL setup. The USB updater and audio on a physical FM-1 still need an
owner test. [Build and verification results](REPORT-DONE.md)

- **Missa** shows the selected day’s observance and rank with a static altar scene.
- **Calendarium** covers the U.S. national calendar from 2026 through 2030,
  including optional memorials and alternative observances. Set the date
  with OCT− / OCT+ or with SELECT in Calendarium.
- **Cantus** plays *Salve Regina*, *Alma Redemptoris Mater*,
  *Ave Regina Caelorum*, *Regina Caeli*, and *Holy God, We Praise Thy Name*.
  Play with organ, choir or bell timbres, and select any voice of the hymn.
- **Rosarium** follows all four mystery sets and lights the current bead.
  Open the prayer text with GLO. Press SAVE to keep your place and settings.

[Try MISSA in your browser](https://michaelaperry.github.io/MassInMyFM1/) · [Manual](docs/MANUAL.md) · [Controls](docs/CONTROLS.md) · [Install and restore V15](docs/INSTALL.md) · [Licensing](LICENSING.md)

## Build and test

```sh
make -C tests
make -C tools/preview
native/build.sh
```

The device build needs the JieLi toolchain, AC79 SDK and Pillow.
The package, application binary, firmware metadata and checksums land in
`build/`. Run `native/build.sh --host` for the upstream host simulator.
See [BUILD.md](docs/BUILD.md) for setup.

MISSA is for private prayer, listening and liturgical study. The altar
scene is static. The calendar uses national U.S. observances and the
Sunday Ascension convention. [Calendar scope and sources](docs/RESEARCH-CALENDAR.md)
