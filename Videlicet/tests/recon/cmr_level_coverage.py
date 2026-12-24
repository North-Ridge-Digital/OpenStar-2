"""Per-level tile coverage of an unlicensed CMR (reads the header and tile directory only; read-only).

usage: python cmr_level_coverage.py <file.cmr> [<lon> <lat>]
Prints each level's tile count and how many directory entries are zero (absent tiles); with a
longitude/latitude, whether the tile holding that point exists at each level.
"""
import struct
import sys

path = sys.argv[1]
with open(path, "rb") as f:
    raw = f.read(0xCC)
    magic = raw[:32].split(b"\0")[0].decode("latin1")
    v = struct.unpack("<26i", raw[0x20:0x20 + 104])
    table_offset, width, height, bits, tw, th, codec = v[:7]
    lat = [v[14 + k] * 1e-8 + v[10 + k] for k in range(4)]
    lon = [v[22 + k] * 1e-8 + v[18 + k] for k in range(4)]
    print(magic, "size", width, "x", height, "tile", tw, th, "codec", codec, "bits", bits)
    print("lon", lon[0], lon[1], "lat", lat[0], lat[2])
    f.seek(table_offset)
    level = 0
    levels = []
    while True:
        sw, sh = tw << level, th << level
        if level and (sh > height or sw > width):
            break
        rows, cols = -(-height // sh), -(-width // sw)
        data = f.read(rows * cols * 8)
        offs = [int.from_bytes(data[8 * k:8 * k + 8], "big") for k in range(rows * cols)]
        levels.append((rows, cols, offs))
        zero = sum(1 for o in offs if o == 0)
        print(f"level {level:2d}: {cols}x{rows} tiles, {zero} zero entries ({100.0 * zero / len(offs):.1f}%)")
        level += 1
    if len(sys.argv) > 3:
        x, y = float(sys.argv[2]), float(sys.argv[3])
        fx = (x - lon[0]) / (lon[1] - lon[0])
        south, north = lat[2], lat[0]
        fy = (y - south) / (north - south) if south <= north else (y - north) / (south - north)
        for lv, (rows, cols, offs) in enumerate(levels):
            px, py = fx * width / (1 << lv), fy * height / (1 << lv)
            c, r = int(px // tw), int(py // th)
            o = offs[c + r * cols] if 0 <= c < cols and 0 <= r < rows else None
            print(f"level {lv:2d}: tile col {c} row {r} offset {o}")
