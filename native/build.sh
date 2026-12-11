#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
out="$root/build"
base="$out/fm1-base"
staged="$out/missa"
revision=146c05cbfff401566e0d139177ea7a2c774a7b0a
case "${1:-}" in
    "") [[ $# == 0 ]]; package=missa.fwsc ;;
    --host) [[ $# == 1 ]]; package= ;;
    --release) [[ $# == 2 && "$2" =~ ^[0-9]{1,2}\.[0-9]{1,2}(\.[0-9]{1,2})?(-[A-Za-z0-9]+)?$ ]]
        package="missa-$2.fwsc" ;;
    *) echo "Usage: native/build.sh [--host | --release X.Y.Z]" >&2; exit 2 ;;
esac
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
export AC79_SDK="${AC79_SDK:-$HOME/.jieli/ac79-sdk}"
mkdir -p "$out" "$staged/docs/screens" "$staged/app"
if [[ ! -d "$base/.git" ]]; then
    git init -q "$base"
    git -C "$base" remote add origin https://github.com/charlesvestal/fm1-base.git
fi
if [[ "$(git -C "$base" rev-parse --verify HEAD 2>/dev/null || true)" != "$revision" ]]; then
    git -C "$base" fetch --depth 1 origin "$revision"
    git -C "$base" checkout -q --detach "$revision"
fi
git -C "$base" submodule update --init --recursive
if [[ -n "$package" ]]; then
    if git -C "$base" apply --check "$root/native/fm1-base.patch" 2>/dev/null; then
        git -C "$base" apply "$root/native/fm1-base.patch"
    else
        git -C "$base" apply --check --reverse "$root/native/fm1-base.patch"
    fi
fi
cp "$root"/app/* "$staged/app/"
cp "$root/docs/screens/missa.png" "$staged/docs/screens/"
"${PYTHON:-python3}" "$base/tools/build.py" "$staged/app" "$@"
cp "$staged/firmware.json" "$out/"
if [[ -n "$package" ]]; then
    cp "$staged/app/build/$package" "$out/"
    app_bin="${package%.fwsc}-app.bin"
    cp "$staged/app/build/missa.bin" "$out/$app_bin"
    (cd "$out" && sha256sum "$package" "$app_bin" firmware.json > SHA256SUMS)
fi
