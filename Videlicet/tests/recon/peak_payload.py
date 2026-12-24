"""Decode a PEAK file's payload (mirrors src/peak/container.cpp) and dump the
tag stream around a byte offset. Read-only.

usage: python peak_payload.py <file.peak> [offset [before after]] [--out payload.bin]
"""
import struct
import sys
import zlib

HEADER = 36


def payload(path):
    b = open(path, "rb").read()
    flags = struct.unpack_from("<I", b, 32)[0]
    if ((flags >> 8) & 255) == 0:
        return b[HEADER:]
    out = bytearray()
    pos = HEADER
    while pos < len(b):
        stored = struct.unpack_from("<I", b, pos)[0]
        mode = struct.unpack_from(">I", b, pos + 4)[0]
        enc = b[pos + 8:pos + 8 + stored]
        out += enc if mode == 0xFFFFFFFF else zlib.decompress(enc)
        pos += 8 + stored
    return bytes(out)


def dump(data, offset, before=96, after=64):
    lo, hi = max(0, offset - before), min(len(data), offset + after)
    for at in range(lo, hi, 16):
        row = data[at:min(at + 16, hi)]
        hexs = " ".join("%02x" % c for c in row)
        mark = "  <-- offset" if at <= offset < at + 16 else ""
        print("%08x  %-47s%s" % (at, hexs, mark))


if __name__ == "__main__":
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    data = payload(args[0])
    if "--out" in sys.argv:
        open(sys.argv[sys.argv.index("--out") + 1], "wb").write(data)
    print("payload bytes:", len(data))
    if len(args) > 1:
        dump(data, int(args[1]), *(int(x) for x in args[2:4]))
