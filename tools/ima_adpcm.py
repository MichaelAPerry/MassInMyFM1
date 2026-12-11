"""MPFM1's four-bit IMA block format, low nibble first.

SPDX-License-Identifier: MIT
Copyright (c) 2026 Michael Perry
Adapted from MPFM1 tools/adpcm.py.
"""
import struct

STEPS = (
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37,
    41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173,
    190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658,
    724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066,
    2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484,
    7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500,
    20350, 22385, 24623, 27086, 29794, 32767,
)
INDEX_DELTA = (-1, -1, -1, -1, 2, 4, 6, 8)
BLOCK = 256


def encode(pcm):
    predictor = pcm[0]
    estimate = abs(pcm[1] - predictor)
    index = next((i for i, step in enumerate(STEPS) if step * 2 >= estimate), 88)
    data = bytearray()
    samples = [*pcm, *([0] * (-len(pcm) % BLOCK))]
    for start in range(0, len(samples), BLOCK):
        data.extend(struct.pack("<hBB", predictor, index, 0))
        for position in range(start, start + BLOCK):
            error = samples[position] - predictor
            code = 8 if error < 0 else 0
            distance = abs(error)
            step = STEPS[index]
            delta = step >> 3
            for bit, quantum in ((4, step), (2, step >> 1), (1, step >> 2)):
                if distance >= quantum:
                    distance -= quantum
                    delta += quantum
                    code |= bit
            predictor += -delta if error < 0 else delta
            predictor = min(32767, max(-32768, predictor))
            index = min(88, max(0, index + INDEX_DELTA[code & 7]))
            if position & 1:
                data[-1] |= code << 4
            else:
                data.append(code)
    return bytes(data)
