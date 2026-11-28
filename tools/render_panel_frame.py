#!/usr/bin/env python3
"""Render a Yuanxi NSF1 framebuffer stream to an inspectable PNG."""

import argparse
import struct
from pathlib import Path

from PIL import Image


COLORS = {
    "white": (246, 244, 236),
    "black": (24, 25, 24),
    "red": (191, 52, 43),
    "yellow": (218, 154, 12),
}


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--scale", type=int, default=2)
    args = parser.parse_args()

    data = args.source.read_bytes()
    if len(data) < 24 or data[:4] != b"NSR1":
        raise SystemExit("not an NSR1 panel frame")

    width, height = struct.unpack_from("<HH", data, 4)
    encoded_length = struct.unpack_from("<I", data, 16)[0]
    if len(data) < 24 + encoded_length:
        raise SystemExit("truncated RLE frame")

    palette = [
        COLORS["white"],
        COLORS["black"],
        COLORS["red"],
        COLORS["yellow"],
    ]
    image = Image.new("RGB", (width, height))
    pixels = image.load()
    pixel = 0
    for packet in data[24 : 24 + encoded_length]:
        run = (packet & 0x3F) + 1
        color = palette[packet >> 6]
        for _ in range(run):
            if pixel >= width * height:
                break
            pixels[pixel % width, pixel // width] = color
            pixel += 1

    if args.scale > 1:
        image = image.resize(
            (width * args.scale, height * args.scale), Image.Resampling.NEAREST
        )
    args.output.parent.mkdir(parents=True, exist_ok=True)
    image.save(args.output)
    print(f"{args.output} ({width}x{height})")


if __name__ == "__main__":
    main()
