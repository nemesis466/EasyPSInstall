#!/usr/bin/env python3
import math
import struct
import sys
import zlib

SIZE = 512
OUT = sys.argv[1] if len(sys.argv) > 1 else "sce_sys/icon0.png"

def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xffffffff)

rows = []
for y in range(SIZE):
    row = bytearray([0])
    for x in range(SIZE):
        dx, dy = x - 256, y - 256
        glow = max(0.0, 1.0 - math.sqrt(dx * dx + dy * dy) / 420.0)
        r, g, b = int(8 + 9 * glow), int(17 + 25 * glow), int(32 + 48 * glow)
        if 110 <= x <= 401 and 110 <= y <= 401:
            edge = min(x - 110, 401 - x, y - 110, 401 - y)
            if edge < 8:
                r, g, b = 45, 139, 255
        if 190 <= x <= 322 and 180 <= y <= 330:
            if x < 204 or x > 308 or y < 194 or y > 316:
                r, g, b = 88, 169, 255
            elif 244 <= y <= 258 and 210 <= x <= 300:
                r, g, b = 220, 238, 255
        row.extend((r, g, b, 255))
    rows.append(bytes(row))

png = bytes([137, 80, 78, 71, 13, 10, 26, 10])
png += chunk(b"IHDR", struct.pack(">IIBBBBB", SIZE, SIZE, 8, 6, 0, 0, 0))
png += chunk(b"IDAT", zlib.compress(b"".join(rows), 9))
png += chunk(b"IEND", b"")
with open(OUT, "wb") as f:
    f.write(png)
print(f"Generated {OUT} ({len(png)} bytes)")
