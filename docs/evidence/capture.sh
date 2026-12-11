#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Capture the packaged firmware with the patched fm1-emu batch runner.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
emu="$(realpath "${1:?pass the path to patched fm1-emu}")"
base="$(realpath -m "${2:-$root/build/emu/review-final}")"
package="$root/build/missa.fwsc"

capture() (
    local name="$1" ms="$2" keys="$3" snapshots="$4"
    mkdir -p "$base/$name/work"
    cd "$base/$name"
    FM1_CAPTURE_FAST=1 "$emu" --fwsc "$package" --ms "$ms" --keys "$keys" \
        --snap "$snapshots" --wav audio.wav > run.log 2>&1
)

capture salve-regina 50200 '540:SCL,820:SCL,1100:ALGO:-5,2100:PLAY' \
    '2000,2260,2440,31000' &
pids=("$!")
capture ui 3100 '540:SCL,820:SCL,1090:PLAY,1810:SCL,2020:PLAY,2300:SELECT:+10' \
    '400,790,1050,1440,1700,2180,2900' &
pids+=("$!")
capture home 850 '' '700' &
pids+=("$!")
preset=''
time=1350
for part in all soprano alto tenor bass; do
    capture "holy-god-$part" 35300 "540:SCL,820:SCL,1080:K1:+1${preset},2100:PLAY" \
        '2000,2300,4250,16400' &
    pids+=("$!")
    preset="$preset,$time:PRESETS:+1"
    time=$((time + 150))
done
failed=0
for pid in "${pids[@]}"; do
    wait "$pid" || failed=1
done
exit "$failed"
