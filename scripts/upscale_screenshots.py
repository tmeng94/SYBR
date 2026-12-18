#!/usr/bin/env python3
"""
Convert 24-bit uncompressed BMP screenshots captured on Cardputer-Adv (Fn + P)
into crisp nearest-neighbor upscaled PNG images for GitHub READMEs & docs.

Usage:
    python scripts/upscale_screenshots.py <input_dir_or_bmp> [output_dir] [scale]

Example:
    python scripts/upscale_screenshots.py E:\\sybr\\screenshots docs\\images 3
"""

import pathlib
import struct
import sys
import zlib


def read_bmp_24bit(path: pathlib.Path) -> tuple[int, int, bytes]:
    data = path.read_bytes()
    if len(data) < 54 or data[:2] != b"BM":
        raise ValueError(f"{path}: not a valid BMP file")

    pixel_offset = struct.unpack_from("<I", data, 10)[0]
    dib_size = struct.unpack_from("<I", data, 14)[0]
    if dib_size < 40:
        raise ValueError(f"{path}: unsupported BMP header size {dib_size}")

    width, height = struct.unpack_from("<ii", data, 18)
    planes, bpp, compression = struct.unpack_from("<HHI", data, 26)
    if planes != 1 or bpp != 24 or compression != 0:
        raise ValueError(f"{path}: expected uncompressed 24-bit BMP (got {bpp}-bit, comp={compression})")

    top_down = height < 0
    abs_h = abs(height)
    row_stride = (width * 3 + 3) & ~3

    rgb_rows = []
    for row_idx in range(abs_h):
        src_y = row_idx if top_down else (abs_h - 1 - row_idx)
        start = pixel_offset + src_y * row_stride
        row_bgr = data[start : start + width * 3]
        if len(row_bgr) < width * 3:
            raise ValueError(f"{path}: truncated pixel data")
        # Convert BGR -> RGB
        row_rgb = bytearray(width * 3)
        row_rgb[0::3] = row_bgr[2::3]
        row_rgb[1::3] = row_bgr[1::3]
        row_rgb[2::3] = row_bgr[0::3]
        rgb_rows.append(bytes(row_rgb))

    return width, abs_h, b"".join(rgb_rows)


def upscale_nearest(width: int, height: int, rgb: bytes, scale: int) -> tuple[int, int, bytes]:
    if scale <= 1:
        return width, height, rgb
    out_w = width * scale
    out_h = height * scale
    out_rows = []
    row_bytes = width * 3
    for y in range(height):
        src_row = rgb[y * row_bytes : (y + 1) * row_bytes]
        scaled_row = bytearray()
        for x in range(width):
            px = src_row[x * 3 : x * 3 + 3]
            scaled_row.extend(px * scale)
        row_bytes_scaled = bytes(scaled_row)
        for _ in range(scale):
            out_rows.append(row_bytes_scaled)
    return out_w, out_h, b"".join(out_rows)


def png_chunk(chunk_type: bytes, payload: bytes) -> bytes:
    crc = zlib.crc32(chunk_type + payload) & 0xFFFFFFFF
    return struct.pack(">I", len(payload)) + chunk_type + payload + struct.pack(">I", crc)


def write_png_rgb(path: pathlib.Path, width: int, height: int, rgb: bytes) -> None:
    raw = bytearray()
    stride = width * 3
    for y in range(height):
        raw.append(0)  # Filter type 0 (None)
        raw.extend(rgb[y * stride : (y + 1) * stride])

    ihdr = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    idat = zlib.compress(bytes(raw), level=9)
    png = b"\x89PNG\r\n\x1a\n" + png_chunk(b"IHDR", ihdr) + png_chunk(b"IDAT", idat) + png_chunk(b"IEND", b"")
    path.write_bytes(png)


def main() -> int:
    if len(sys.argv) < 2:
        print(__doc__.strip())
        return 1

    src = pathlib.Path(sys.argv[1])
    out_dir = pathlib.Path(sys.argv[2]) if len(sys.argv) >= 3 else pathlib.Path("docs/images")
    scale = int(sys.argv[3]) if len(sys.argv) >= 4 else 3

    out_dir.mkdir(parents=True, exist_ok=True)
    bmp_files = [src] if src.is_file() else sorted(src.glob("*.bmp")) + sorted(src.glob("*.BMP"))
    bmp_files = sorted(set(bmp_files))

    if not bmp_files:
        print(f"No .bmp files found in {src}")
        return 1

    for bmp in bmp_files:
        w, h, rgb = read_bmp_24bit(bmp)
        uw, uh, up_rgb = upscale_nearest(w, h, rgb, scale)
        out_path = out_dir / (bmp.stem + ".png")
        write_png_rgb(out_path, uw, uh, up_rgb)
        print(f"Converted {bmp} ({w}x{h}) -> {out_path} ({uw}x{uh})")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
