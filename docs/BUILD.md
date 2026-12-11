# Building MISSA (development)

Run the Python and C reference tests and check the generated scores.

```sh
make -C tests
```

Firmware integration uses upstream [fm1-base](https://github.com/charlesvestal/fm1-base).
The verified application contract is `include/plat.h` plus `template/app.h`: `app_render`, `app_init`, `app_ui_init`, `app_frame`, `app_input_only`, `app_panic`, `app_say`. The LCD is 240×240. Physical input is `plat_buttons()`, `plat_enc()`, `plat_keys()`. Persistent data is `plat_store_load/save`.

Firmware compilation requires a native upstream checkout and its documented SDK/toolchain; it has **not yet been executed**. No .fwsc image has been produced. The work is a validated **reference-engine foundation**, not yet a flashable firmware.

The standalone Linux preview requires a C compiler, Make and Python 3.
Run `make -C tools/preview` to render the app to `docs/screens/`.
See [the preview notes](../tools/preview/README.md) for stub and font details.
