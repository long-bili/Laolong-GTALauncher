#!/usr/bin/env python3
"""Generate the launcher icon (ICO with a 256px PNG frame) — no dependencies."""
import struct
import zlib
from pathlib import Path

SIZE = 256
SS = 2  # supersampling


def rounded_rect_alpha(x, y, w, h, r):
    # distance to a rounded rectangle, 0 inside
    cx = min(max(x, r), w - r)
    cy = min(max(y, r), h - r)
    dx, dy = x - cx, y - cy
    return (dx * dx + dy * dy) ** 0.5 - r


def lerp(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


def pixel(x, y):
    """Colour + alpha at a supersampled coordinate."""
    u, v = x / (SIZE * SS), y / (SIZE * SS)
    # background: rounded square with a magenta -> violet -> teal gradient
    d = rounded_rect_alpha(u * SIZE, v * SIZE, SIZE, SIZE, 58 * SIZE / 256)
    if d > 1:
        return (0, 0, 0, 0)
    alpha = 255 if d < -0.5 else int(255 * max(0.0, min(1.0, 0.5 - d)))
    t = (u * 0.55 + v * 0.75)
    c1, c2, c3 = (255, 45, 138), (150, 60, 200), (0, 214, 200)
    col = lerp(c1, c2, min(1.0, t / 0.62)) if t < 0.62 else lerp(c2, c3, min(1.0, (t - 0.62) / 0.5))
    # subtle top-left highlight
    hl = max(0.0, 1.0 - ((u ** 2 + v ** 2) ** 0.5) / 1.1) * 0.22
    col = tuple(min(255, int(c + 255 * hl)) for c in col)

    # the "L": vertical stroke + foot, dark, rounded ends
    def seg(x0, y0, x1, y1, r):
        # distance to a thick segment
        ax, ay, bx, by = x0, y0, x1, y1
        vx, vy = bx - ax, by - ay
        t2 = max(0.0, min(1.0, ((u - ax) * vx + (v - ay) * vy) / (vx * vx + vy * vy)))
        px, py = ax + vx * t2, ay + vy * t2
        return ((u - px) ** 2 + (v - py) ** 2) ** 0.5 - r

    s = 1.0
    d1 = seg(0.36, 0.24, 0.36, 0.71, 0.055)
    d2 = seg(0.36, 0.71, 0.68, 0.71, 0.055)
    dd = min(d1, d2)
    if dd < 0.004:
        a = 1.0 if dd < 0 else max(0.0, 1.0 - dd / 0.004)
        col = tuple(int(col[i] * (1 - a) + (18, 10, 15)[i] * a) for i in range(3))
    # teal dot at the top right of the L
    dx, dy = u - 0.70, v - 0.28
    dr = (dx * dx + dy * dy) ** 0.5
    if dr < 0.075:
        a = 1.0 if dr < 0.071 else max(0.0, 1.0 - (dr - 0.071) / 0.004)
        dot = (0, 230, 214) if dr < 0.036 else (18, 10, 15)
        col = tuple(int(col[i] * (1 - a) + dot[i] * a) for i in range(3))
    return (*col, alpha)


def build_png():
    raw = bytearray()
    for y in range(SIZE):
        raw.append(0)
        for x in range(SIZE):
            r = g = b = a = 0
            for sy in range(SS):
                for sx in range(SS):
                    rr, gg, bb, aa = pixel(x * SS + sx, y * SS + sy)
                    r += rr * aa
                    g += gg * aa
                    b += bb * aa
                    a += aa
            n = SS * SS
            if a == 0:
                raw += bytes((0, 0, 0, 0))
            else:
                raw += bytes((r // a, g // a, b // a, a // n))
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", SIZE, SIZE, 8, 6, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(bytes(raw), 9))
    png += chunk(b"IEND", b"")
    return png


png = build_png()
ico = struct.pack("<HHH", 0, 1, 1)
ico += struct.pack("<BBBBHHII", 0, 0, 0, 0, 1, 32, len(png), 22)
ico += png
out = Path(__file__).resolve().parent.parent / "native" / "src" / "app.ico"
out.write_bytes(ico)
print(f"icon -> {out} ({len(ico)} bytes)")
