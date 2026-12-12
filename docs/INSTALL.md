# Install MISSA on an FM-1

MISSA is a development build. Physical FM-1 validation is pending. Back up
anything you wish to keep. Use a direct USB data connection and leave any
bootloader update option off.

The first installation of the version that adds Lectio starts from default
settings. At startup, set and confirm the date on the Today screen. Subsequent
starts use the settings saved by this version.

## Get a package

Run `native/build.sh` to create `build/missa.fwsc`. The same directory
contains the app binary, firmware metadata and `SHA256SUMS`. Check the set
with `(cd build && sha256sum -c SHA256SUMS)`.
[Build instructions](BUILD.md)

## Browser installer

Open the install page in Chrome or Edge over HTTPS or localhost. It
downloads the published package and checks SHA-256 before enabling
**Install MISSA**. Connect one FM-1, press the button and allow MIDI SysEx
when prompted. Leave the USB cable connected through the restart.
[Browser installer](https://michaelaperry.github.io/MassInMyFM1/install.html)

Open **Use a local package** to install a file you built or already have.
Compare its displayed SHA-256 with the build's checksum. For a local preview,
serve the repository with `python3 -m http.server 8000` and open
`http://localhost:8000/site/install.html`.

## Dinghy installer

With Python 3, install `mido` and `python-rtmidi` in a virtual environment.
Use Dinghy’s updater with the package and follow its device prompt.

```sh
python3 /path/to/dinghy/tools/fm1_install.py --info
python3 /path/to/dinghy/tools/fm1_install.py /path/to/missa.fwsc
```

[Dinghy tools](https://github.com/zvenson/dinghy/tree/main/tools)

## Restore stock V15

Download the original **FM-1.fwsc** from M-VAVE. Select it under **Return to
stock V15** in the browser installer. The button becomes available after
the file passes the V15 hash check. The Dinghy installer can also write it.
[M-VAVE downloads](https://www.m-vave.com/download)

## USB rescue

Hold **OCT−** while switching the FM-1 on. Connect in this state and install
a working package. If a browser update stops partway through, reconnect
and retry with the same package. Keep a copy of official V15 for recovery.
