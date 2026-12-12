# Build MISSA

Run the existing C and Python tests and the standalone 240×240 preview.

```sh
make -C tests
make -C tools/preview
```

Regenerate the firmware lectionary after editing its references, Gospel
files or calendar with `python3 tools/lectionary/pack.py`. It prints the
flash and decode-buffer sizes. See [lectionary sources](../data/lectionary/SOURCES.md).

## Native firmware

MISSA stages its application on fm1-base revision
`146c05cbfff401566e0d139177ea7a2c774a7b0a`. The device build needs Python
with Pillow, the JieLi pi32v2 toolchain and the AC79 SDK. Defaults point to
`~/.jieli/toolchain` and `~/.jieli/ac79-sdk`. Set `JIELI_TOOLCHAIN` and
`AC79_SDK` to use different locations. The upstream setup script verifies
the vendor downloads against its lockfile.

```sh
native/build.sh
(cd build && sha256sum -c SHA256SUMS)
```

Outputs are `build/missa.fwsc`, `build/missa-app.bin`,
`build/firmware.json` and `build/SHA256SUMS`. To build a versioned package
locally, use `native/build.sh --release X.Y.Z`. The tool writes only local
build artifacts. [Pinned upstream build tools](https://github.com/charlesvestal/fm1-base/tree/146c05cbfff401566e0d139177ea7a2c774a7b0a/tools)

## Upstream host simulator

```sh
native/build.sh --host
mkdir -p build/host-smoke
build/missa/app/build/host/missa_host tests/host-smoke.txt build/host-smoke
```

GitHub Actions runs the host build, scripted smoke, reference tests and
the standalone layout checks. See [REPORT-DONE](../REPORT-DONE.md) for the
device build and emulator evidence.

## Pages preview

The website installs and emulates the same `site/missa.fwsc`. When updating
the website's package, copy a checked device build into `site/` with its
checksum and refresh the screenshots and samples from that build. The device
build prints the path of the generated screen-reader words JSON in
`build/missa/app/web/words/`. Copy that file into `site/words/`.

```sh
cp build/missa.fwsc site/
(cd site && sha256sum missa.fwsc > missa.fwsc.sha256 && sha256sum -c missa.fwsc.sha256)
mkdir -p build/pages
cp -r site/. build/pages/
cp -r docs/screens build/pages/screens
rustup target add wasm32-unknown-unknown
tools/site_emu.sh build/pages
python3 -m http.server 8000 --directory build/pages
```

Pages uses the same emulator assembly script. The emulator carries the FM-1
loader's audio PLL values into its boot state so the firmware can use its
normal I2S startup. The package on the site is suitable for the installer
as well as the emulator.
