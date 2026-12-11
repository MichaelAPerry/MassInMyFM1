#!/usr/bin/env python3
"""Check the long Organ captures from the MISSA firmware at 44.1 kHz."""
from array import array
from math import log10, log2, sqrt
from pathlib import Path
import re
from statistics import median
import sys
import wave

ROOT = Path(__file__).resolve().parents[2]
RATE = 44100
PARTS = ("soprano", "alto", "tenor", "bass")


def read_pcm(path):
    with wave.open(str(path), "rb") as wav:
        assert (wav.getframerate(), wav.getnchannels(), wav.getsampwidth()) == (RATE, 2, 2)
        samples = array("h", wav.readframes(wav.getnframes()))
    if sys.byteorder == "big":
        samples.byteswap()
    return samples


def check_capture(path, minimum):
    pcm = read_pcm(path)
    left = pcm[::2]
    assert pcm[1::2] == left, f"{path.name}: channels differ"
    onset = next(i for i, sample in enumerate(left) if abs(sample) > 120)
    duration = (len(left) - onset) / RATE
    peak = 20 * log10(max(map(abs, pcm)) / 32768)
    clipped = sum(sample in (-32768, 32767) for sample in pcm)
    curvature = max(abs(a - 2 * b + c) for a, b, c in zip(left, left[1:], left[2:]))
    repeated = sum(
        left[i:i+256] == left[i-256:i] and any(left[i:i+256])
        for i in range(256, len(left) - 255, 256)
    )
    assert duration >= minimum and -7 <= peak <= -3, path.name
    assert not clipped and not repeated and curvature < 400, path.name
    print(f"{path.stem}: {len(left) / RATE:.3f}s, {duration:.3f}s after onset, "
          f"{peak:.2f} dBFS, {clipped} clipped samples, "
          f"{curvature} max second difference, {repeated} repeated DMA halves")
    return left, onset


def check_pitch(samples, onset, score, part, tempo):
    header = (ROOT / "app" / f"{score}_score.h").read_text()
    errors = []
    for match in re.finditer(r"\{(\d+),(\d+),\d+,1,(\d+)\}", header):
        tick, pitch, voice = map(int, match.groups())
        if voice != part:
            continue
        start = onset + int((tick * 60 / (tempo * 96) + .075) * RATE)
        stop = start + int(.055 * RATE)
        if stop > len(samples):
            break
        # Interpolated upward zero crossings during the steady part of each note.
        crossings = [
            i - 1 - samples[i-1] / (samples[i] - samples[i-1])
            for i in range(start, stop) if samples[i-1] < 0 <= samples[i]
        ]
        assert len(crossings) >= 4, (score, part, tick)
        period = median(b - a for a, b in zip(crossings, crossings[1:]))
        frequency = 440 * 2 ** ((pitch - 69) / 12)
        errors.append(abs(1200 * log2(RATE / (period * frequency))))
    assert errors and max(errors) < 5, (score, part)
    print(f"  {len(errors)} note onsets checked, maximum error {max(errors):.3f} cents")
    return len(errors)


def main():
    base = Path(__file__).resolve().parent
    chant, onset = check_capture(base / "emu-salve-regina.wav", 45)
    assert check_pitch(chant, onset, "salve_regina", 0, 75) == 145

    ensemble, onset = check_capture(base / "emu-holy-god-all.wav", 30)
    solos = []
    for part, name in enumerate(PARTS):
        solo, start = check_capture(base / f"emu-holy-god-{name}.wav", 30)
        assert check_pitch(solo, start, "holy_god", part, 100) >= 35
        solos.append(solo[start:])
    # Check that the full capture follows the phase-aligned sum of the four
    # verified parts. Relative gain and the mixer's soft knee can vary.
    full = ensemble[onset::17]
    summed = [sum(voices) for voices in zip(*(solo[::17] for solo in solos))]
    full = full[:len(summed)]
    correlation = sum(a * b for a, b in zip(full, summed)) / sqrt(
        sum(a * a for a in full) * sum(b * b for b in summed))
    assert correlation > .98, correlation
    print(f"Ensemble correlation against verified solo tracks: {correlation:.5f}")

    if len(sys.argv) > 1:
        miku = read_pcm(Path(sys.argv[1]))
        print(f"Miku-FM comparison: {len(miku) / (2 * RATE):.3f}s, "
              f"{20 * log10(max(map(abs, miku)) / 32768):.2f} dBFS sample peak")


if __name__ == "__main__":
    main()
