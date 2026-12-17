#!/usr/bin/env python3
"""Pure-Python crisp pixel-art icon generator for SAW - Sunila Agent Woman!
Produces packaging/icon_512.png and packaging/SAW.ico (with zero external deps).
"""

import math
import os
import struct
import zlib


def write_png(path, w, h, rgba_bytes):
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    raw = bytearray()
    stride = w * 4
    for y in range(h):
        raw.append(0)
        raw.extend(rgba_bytes[y * stride : (y + 1) * stride])

    ihdr = struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", ihdr))
        f.write(chunk(b"IDAT", zlib.compress(bytes(raw), 9)))
        f.write(chunk(b"IEND", b""))


def write_ico_from_png(ico_path, png_bytes_list):
    # Modern Windows Vista+ ICO supports embedded PNG entries directly
    count = len(png_bytes_list)
    header = struct.pack("<HHH", 0, 1, count)
    offset = 6 + count * 16
    entries = bytearray()
    body = bytearray()
    for size, data in png_bytes_list:
        s = 0 if size >= 256 else size
        entries.extend(struct.pack("<BBBBHHII", s, s, 0, 0, 1, 32, len(data), offset))
        body.extend(data)
        offset += len(data)
    with open(ico_path, "wb") as f:
        f.write(header + entries + body)


def render_icon(size):
    buf = bytearray(size * size * 4)
    cx = cy = size / 2.0
    r_outer = size * 0.46
    r_mid = size * 0.34
    r_in = size * 0.21

    # 12x14 Agent Sunila emblem
    sprite = [
        "....HHHH....",
        "...HHHHHH...",
        "..HHSSSSHH..",
        "..HSCSCSHH..",
        "..HSSSSSSH..",
        "..HH.SS.HH..",
        "...TTTTTT...",
        "..TTTTTTTT..",
        "..T.TTTT.TT.",
        "..T.GGGG.T..",
        "....TTTT....",
        "...TT..TT...",
        "...TT..TT...",
        "..HH....HH..",
    ]
    colors = {
        "H": (20, 18, 29, 255),
        "S": (198, 134, 88, 255),
        "C": (72, 202, 228, 255),
        "T": (230, 57, 70, 255),
        "G": (255, 200, 87, 255),
    }

    px_scale = max(1, int(size * 0.042))
    sw = 12 * px_scale
    sh = 14 * px_scale
    sox = int(cx - sw / 2)
    soy = int(cy - sh / 2)

    for y in range(size):
        for x in range(size):
            dx = x + 0.5 - cx
            dy = y + 0.5 - cy
            d = math.hypot(dx, dy)
            idx = (y * size + x) * 4

            if d > r_outer:
                buf[idx : idx + 4] = b"\x00\x00\x00\x00"
                continue

            # Rounded gold spy-badge outer rim
            if d > r_outer - size * 0.045:
                r, g, b = 255, 200, 87
            elif d > r_outer - size * 0.065:
                r, g, b = 12, 18, 30
            else:
                # Deep midnight radar background
                r, g, b = 14, 28, 48
                # Subtle radar grid
                step = max(2, size // 12)
                if x % step == 0 or y % step == 0:
                    r, g, b = 24, 52, 78
                # Radar rings
                if abs(d - r_mid) < max(1.0, size * 0.008) or abs(d - r_in) < max(1.0, size * 0.008):
                    r, g, b = 34, 128, 98
                # Emerald radar sweep wedge
                ang = math.atan2(dy, dx)
                if -1.1 < ang < -0.35:
                    t = (ang + 1.1) / 0.75
                    r = int(r + (61 - r) * t * 0.45)
                    g = int(g + (245 - g) * t * 0.45)
                    b = int(b + (167 - b) * t * 0.45)
                # Blinking crimson target blip
                bx = cx + size * 0.22
                by = cy - size * 0.20
                if math.hypot(x - bx, y - by) < size * 0.032:
                    r, g, b = 255, 77, 109

            buf[idx] = r
            buf[idx + 1] = g
            buf[idx + 2] = b
            buf[idx + 3] = 255

    # Stamp Agent Sunila emblem in the center with a crisp dark drop shadow
    for sy_i, row in enumerate(sprite):
        for sx_i, ch in enumerate(row):
            if ch not in colors:
                continue
            cr, cg, cb, ca = colors[ch]
            for py in range(px_scale):
                for px in range(px_scale):
                    tx = sox + sx_i * px_scale + px
                    ty = soy + sy_i * px_scale + py
                    if 0 <= tx < size and 0 <= ty < size:
                        i = (ty * size + tx) * 4
                        buf[i : i + 4] = bytes((cr, cg, cb, ca))

    return bytes(buf)


def main():
    os.makedirs("packaging", exist_ok=True)
    png512 = render_icon(512)
    write_png("packaging/icon_512.png", 512, 512, png512)

    ico_entries = []
    for sz in (16, 32, 48, 128, 256):
        tmp = f"packaging/_tmp_{sz}.png"
        write_png(tmp, sz, sz, render_icon(sz))
        with open(tmp, "rb") as f:
            ico_entries.append((sz, f.read()))
        os.remove(tmp)
    write_ico_from_png("packaging/SAW.ico", ico_entries)
    print("Generated packaging/icon_512.png and packaging/SAW.ico")


if __name__ == "__main__":
    main()
