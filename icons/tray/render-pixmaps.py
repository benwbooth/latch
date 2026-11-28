#!/usr/bin/env python3
"""Regenerate embedded SNI ARGB32 icons from the SVG sources with ImageMagick.

Run: nix develop -c python3 icons/tray/render-pixmaps.py
Each output contains a 24px image followed by a 48px image, in network ARGB order.
"""
from pathlib import Path
import subprocess

root = Path(__file__).resolve().parent
for source in sorted(root.glob("latch-tray-*.svg")):
    pixels = bytearray()
    for size in (24, 48):
        rgba = subprocess.check_output([
            "magick", "-background", "none", str(source),
            "-resize", f"{size}x{size}", "-depth", "8", "rgba:-",
        ])
        assert len(rgba) == size * size * 4
        for offset in range(0, len(rgba), 4):
            r, g, b, a = rgba[offset:offset + 4]
            pixels.extend((a, r, g, b))
    (root / "pixmaps" / (source.stem + ".argb")).write_bytes(pixels)
