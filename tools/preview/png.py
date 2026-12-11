"""Convert the preview harness's RGB888 frames to PNG with the stdlib."""
import struct
import sys
import zlib
from pathlib import Path

SIZE = 240


def chunk(kind, data):
    return (struct.pack(">I", len(data)) + kind + data
            + struct.pack(">I", zlib.crc32(kind + data)))


def png(rgb):
    stride = SIZE * 3
    if len(rgb) != stride * SIZE:
        raise ValueError("expected a 240 x 240 RGB888 frame")
    rows = b"".join(b"\0" + rgb[i:i + stride] for i in range(0, len(rgb), stride))
    return (b"\x89PNG\r\n\x1a\n"
            + chunk(b"IHDR", struct.pack(">IIBBBBB", SIZE, SIZE, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(rows, 9))
            + chunk(b"IEND", b""))


if __name__ == "__main__":
    source, destination = map(Path, sys.argv[1:])
    for frame in sorted(source.glob("*.rgb")):
        (destination / (frame.stem + ".png")).write_bytes(png(frame.read_bytes()))
