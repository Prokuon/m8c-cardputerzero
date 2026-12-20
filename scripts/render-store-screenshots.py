#!/usr/bin/env python3
from __future__ import annotations

import binascii
import struct
import subprocess
import tempfile
import zlib
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
PROBE = ROOT / "build" / "cardputerzero-prep" / "m8c_cp0_hud_probe"
OUTPUT_DIR = ROOT / "store" / "screenshots"


def read_ppm(path: Path) -> tuple[int, int, bytes]:
    data = path.read_bytes()
    magic, dimensions, maximum, pixels = data.split(b"\n", 3)
    if magic != b"P6" or maximum != b"255":
        raise ValueError(f"unsupported PPM: {path}")
    width, height = (int(value) for value in dimensions.split())
    expected = width * height * 3
    if len(pixels) != expected:
        raise ValueError(f"unexpected pixel count in {path}")
    return width, height, pixels


def png_chunk(kind: bytes, data: bytes) -> bytes:
    payload = kind + data
    return struct.pack(">I", len(data)) + payload + struct.pack(">I", binascii.crc32(payload) & 0xFFFFFFFF)


def write_png(path: Path, width: int, height: int, rgb: bytes) -> None:
    rows = bytearray()
    stride = width * 3
    for y in range(height):
        rows.append(0)
        rows.extend(rgb[y * stride : (y + 1) * stride])
    png = bytearray(b"\x89PNG\r\n\x1a\n")
    png.extend(png_chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)))
    png.extend(png_chunk(b"IDAT", zlib.compress(bytes(rows), level=9)))
    png.extend(png_chunk(b"IEND", b""))
    path.write_bytes(png)


def capture(name: str, settings_page: int | None, temp_dir: Path) -> None:
    ppm = temp_dir / f"{name}.ppm"
    command = [str(PROBE)]
    if settings_page is not None:
        command.extend(["--settings", str(settings_page)])
    command.append(str(ppm))
    subprocess.run(command, check=True)
    width, height, pixels = read_ppm(ppm)
    if (width, height) != (320, 170):
        raise ValueError(f"unexpected screenshot size: {width}x{height}")
    write_png(OUTPUT_DIR / f"{name}.png", width, height, pixels)


def main() -> None:
    if not PROBE.is_file():
        raise SystemExit(f"missing probe: {PROBE}; run ./scripts/verify-cardputerzero-prep.sh first")
    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="m8c-screenshots-") as directory:
        temp_dir = Path(directory)
        capture("01-main-hud", None, temp_dir)
        capture("02-keymap-settings", 0, temp_dir)
        capture("03-display-settings", 1, temp_dir)
        capture("04-audio-settings", 2, temp_dir)


if __name__ == "__main__":
    main()
