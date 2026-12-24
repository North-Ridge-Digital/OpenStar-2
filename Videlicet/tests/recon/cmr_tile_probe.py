"""Independent Python decode of unlicensed codec-1 CMR tiles (read-only), for cross-checking src/cmr.cpp.

usage: python cmr_tile_probe.py <file.cmr> <lon> <lat> <level> [--png out.png] [--span-tiles N]
Decodes the tile holding lon/lat at <level> (row 0 = south, like the C++ reader) and prints per-channel
statistics, alpha coverage, and decode status. Port of CMRWrapper sub_100021B0 / sub_100023D0.
"""
import struct
import sys


def decode_scanline(packed, count):
    """Port of decode_scanline: returns (values, ok). values has up to `count` entries."""
    out = []
    p = 0
    n_in = len(packed)

    def nxt():
        nonlocal p
        if p >= n_in:
            raise EOFError
        v = packed[p]
        p += 1
        return v

    try:
        while True:
            b = nxt()
            if (b & 0xC0) == 0xC0:
                n = b & 0x3F
                if len(out) + n > count:
                    return out, False
                cur = nxt()
                nibble = 0
                high = False
                for k in range(n):
                    if k:
                        high = not high
                        if high:
                            nibble = nxt()
                            d = nibble >> 4
                            if d != 15:
                                cur = (cur + d - 7) & 0xFF
                            else:
                                low = nibble
                                nibble = nxt()
                                cur = (nibble & 0xF0) | (low & 0x0F)
                        else:
                            d = nibble & 0xF
                            if d != 15:
                                cur = (cur + d - 7) & 0xFF
                            else:
                                cur = nxt()
                    out.append(cur)
            elif not (b & 0x80):
                value = nxt()
                if len(out) + b > count:
                    return out, False
                out.extend([value] * b)
            else:
                n = b & 0x3F
                if len(out) + n > count:
                    return out, False
                for _ in range(n):
                    out.append(nxt())
            if len(out) >= count:
                return out, (len(out) == count and p == n_in)
            if p >= n_in:
                break
    except EOFError:
        return out, False
    return out, (len(out) == count and p == n_in)


class Cmr:
    def __init__(self, path):
        self.f = open(path, "rb")
        raw = self.f.read(0xCC)
        self.magic = raw[:32].split(b"\0")[0].decode("latin1")
        v = struct.unpack("<26i", raw[0x20:0x20 + 104])
        (self.table_offset, self.width, self.height, self.bits, self.tw, self.th, self.codec) = v[:7]
        self.lat = [v[14 + k] * 1e-8 + v[10 + k] for k in range(4)]
        self.lon = [v[22 + k] * 1e-8 + v[18 + k] for k in range(4)]
        self.f.seek(self.table_offset)
        self.levels = []
        level = 0
        while True:
            sw, sh = self.tw << level, self.th << level
            if level and (sh > self.height or sw > self.width):
                break
            rows, cols = -(-self.height // sh), -(-self.width // sw)
            data = self.f.read(rows * cols * 8)
            offs = [int.from_bytes(data[8 * k:8 * k + 8], "big") for k in range(rows * cols)]
            self.levels.append((rows, cols, offs))
            level += 1

    def tile_at(self, lon, lat, level):
        fx = (lon - self.lon[0]) / (self.lon[1] - self.lon[0])
        south, north = self.lat[2], self.lat[0]
        fy = (lat - south) / (north - south) if south <= north else (lat - north) / (south - north)
        px, py = fx * self.width / (1 << level), fy * self.height / (1 << level)
        return int(px // self.tw), int(py // self.th)

    def read_tile(self, col, row, level):
        """Returns (rgba rows [h][w*4], ok_all_rows, (w, h))."""
        rows, cols, offs = self.levels[level]
        lw = int(-(-self.width // (1 << level)))
        lh = int(-(-self.height // (1 << level)))
        w = min(self.tw, lw - col * self.tw)
        h = min(self.th, lh - row * self.th)
        self.f.seek(offs[col + row * cols])
        bpp = self.bits // 8
        ok = True
        img = []
        for y in range(h):
            line = [bytearray(w) for _ in range(bpp)]
            for c in range(bpp):
                ln = struct.unpack("<I", self.f.read(4))[0]
                packed = self.f.read(ln)
                vals, row_ok = decode_scanline(packed, w)
                if not row_ok:
                    ok = False
                line[c][:len(vals)] = bytes(vals[:w])
            img.append(line)
        return img, ok, (w, h)


def stats(img, size):
    w, h = size
    bpp = len(img[0])
    n = w * h
    sums = [0] * bpp
    zero_alpha = full_alpha = black_rgb = 0
    for line in img:
        for c in range(bpp):
            sums[c] += sum(line[c])
        if bpp == 4:
            a = line[3]
            zero_alpha += a.count(0)
            full_alpha += a.count(255)
            r, g, b = line[0], line[1], line[2]
            black_rgb += sum(1 for i in range(w) if r[i] == 0 and g[i] == 0 and b[i] == 0)
    mean = [s / n for s in sums]
    return mean, zero_alpha / n, full_alpha / n, black_rgb / n


if __name__ == "__main__":
    args = sys.argv[1:]
    path, lon, lat, level = args[0], float(args[1]), float(args[2]), int(args[3])
    png = args[args.index("--png") + 1] if "--png" in args else None
    cmr = Cmr(path)
    col, row = cmr.tile_at(lon, lat, level)
    rows, cols, offs = cmr.levels[level]
    print(f"{cmr.magic} {cmr.width}x{cmr.height} codec {cmr.codec} bits {cmr.bits}; level {level} tile col {col} row {row} of {cols}x{rows}, offset {offs[col + row * cols]}")
    img, ok, size = cmr.read_tile(col, row, level)
    mean, za, fa, br = stats(img, size)
    print(f"decode_ok={ok} size={size} mean(R,G,B,A)={[round(m, 1) for m in mean]} alpha==0:{za:.3f} alpha==255:{fa:.3f} rgb==0:{br:.3f}")
    if png:
        from PIL import Image
        w, h = size
        im = Image.new("RGBA", (w, h))
        px = im.load()
        for y in range(h):
            line = img[h - 1 - y]  # row 0 = south: flip so north is up
            for x in range(w):
                px[x, y] = (line[0][x], line[1][x], line[2][x], line[3][x] if len(line) > 3 else 255)
        im.save(png)
        print("wrote", png)
