#!/usr/bin/env python3
"""Check the full decade recorded by capture-decade.sh."""
from math import log10
from pathlib import Path
import sys

from check_audio import RATE, read_pcm


def main(path):
    stereo = read_pcm(path)
    left = stereo[::2]
    assert left == stereo[1::2], "left and right differ"
    del stereo
    raw = left.tobytes()
    peak = 20 * log10(max(map(abs, left)) / 32768)
    clipped = sum(sample in (-32768, 32767) for sample in left)
    repeated = sum(left[i:i+256] == left[i-256:i] and any(left[i:i+256])
                   for i in range(256, len(left) - 255, 256))
    assert -11 <= peak <= -4 and not clipped and not repeated
    times = [2.0] + [26.9 + 17.75 * i for i in range(11)]
    minimum = [23] + [16] * 10 + [11]
    onsets = []
    exemplar = None
    for index, (time, duration) in enumerate(zip(times, minimum)):
        start = round((time - 0.20) * RATE)
        stop = round((times[index + 1] - 0.18) * RATE) if index < 11 else len(left)
        first = next(i for i in range(start, round((time + 0.25) * RATE)) if abs(left[i]) > 120)
        last = next(i for i in range(stop - 1, first, -1) if abs(left[i]) > 120)
        assert (last - first) / RATE > duration, (index, "missing end of prayer")
        onsets.append(first / RATE)
        if 1 <= index <= 10:
            one_second = first + RATE
            if exemplar is None:
                exemplar = raw[2 * one_second:2 * (one_second + 16 * RATE)]
            else:
                assert raw[2 * one_second:2 * (one_second + 16 * RATE)] == exemplar, index
    steps = max(abs(a - b) for a, b in zip(left, left[1:]))
    assert steps < 3500, "sample discontinuity"
    for time in times[1:]:
        # A quiet interval before each panel press catches a clipped tail
        # or a signal caused by the transport itself.
        guard = left[round((time - 0.24) * RATE):round((time - 0.16) * RATE)]
        assert max(map(abs, guard)) < 120, (time, "no quiet gap")
    print("Our Father, 10 Hail Marys and Glory Be")
    print("Onsets (s):", ", ".join(f"{x:.3f}" for x in onsets))
    print("Compared 16 seconds of PCM across all ten Hail Mary takes")
    print(f"{len(left) / RATE:.3f} s, {peak:.2f} dBFS, {steps} max adjacent-sample delta, "
          f"{clipped} clipped samples, {repeated} repeated nonzero DMA halves")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
