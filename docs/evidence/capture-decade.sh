#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
emu="$(realpath "${1:?pass the patched fm1-emu executable}")"
out="$(realpath -m "${2:-$root/build/emu/round5-decade}")"
mkdir -p "$out/work"
cd "$out"
# Open Rosarium, select the first Our Father, then use PLAY for every prayer.
# Return to the beads after caption snapshots to limit LCD work during the capture.
keys='540:SCL,820:SCL,1100:SCL,1400:SELECT:+8,2000:PLAY,8200:GLO'
time=26900
for ((i=0; i<11; i++)); do
    view=450
    if ((i == 0)); then view=9800; fi
    if ((i == 10)); then view=4200; fi
    keys+=",$time:PLAY,$((time + view)):GLO"
    time=$((time + 17750))
done
# The last scheduled PLAY starts Glory Be at 204400 ms.
FM1_CAPTURE_FAST=1 "$emu" --fwsc "$root/build/missa.fwsc" --ms 217400 \
    --keys "$keys" --snap '1800,4320,7820,30020,36320,208120' --wav decade.wav >run.log 2>&1
