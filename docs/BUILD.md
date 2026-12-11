# Build MISSA

Run the existing C and Python tests and the standalone 240×240 preview.

```sh
make -C tests
make -C tools/preview
```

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
