#!/usr/bin/env python
# verify_review.py -- adversarial-review verification helper (review-fix pass).
# Dumps PE bytes at given VAs from I2JPipeline.exe so the reconstructed
# initializers/strings can be checked against the binary. Read-only over G:\.
import os, sys, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import i2jpaths  # noqa: E402

# Binary: --binary <exe> / I2J_BINARY (build via --build / I2J_BUILD).
_NS, _VAS = i2jpaths.common_args(binary=True)
PE = i2jpaths.binary_path(_NS.binary, _NS.build)

def load(path=PE):
    with open(path, "rb") as f:
        data = f.read()
    e_lfanew = struct.unpack_from("<I", data, 0x3C)[0]
    coff = e_lfanew + 4
    nsec = struct.unpack_from("<H", data, coff + 2)[0]
    optsz = struct.unpack_from("<H", data, coff + 16)[0]
    opt = coff + 20
    magic = struct.unpack_from("<H", data, opt)[0]
    assert magic == 0x10b, hex(magic)  # PE32
    image_base = struct.unpack_from("<I", data, opt + 28)[0]
    sec = opt + optsz
    secs = []
    for i in range(nsec):
        s = sec + 40 * i
        name = data[s:s+8].rstrip(b"\0").decode("latin1")
        vsz, va, rsz, raw = struct.unpack_from("<IIII", data, s + 8)
        secs.append((name, va, vsz, raw, rsz))
    return data, image_base, secs

DATA, IB, SECS = load()

def va2off(va):
    rva = va - IB
    for name, sva, vsz, raw, rsz in SECS:
        if sva <= rva < sva + max(vsz, rsz):
            return raw + (rva - sva), name
    raise KeyError(hex(va))

def dump(va, n):
    off, sec = va2off(va)
    b = DATA[off:off+n]
    print("VA 0x%08x  section %s  %d bytes" % (va, sec, n))
    for i in range(0, len(b), 16):
        chunk = b[i:i+16]
        hexs = " ".join("%02x" % c for c in chunk)
        asc = "".join(chr(c) if 32 <= c < 127 else "." for c in chunk)
        print("  %08x  %-47s  %s" % (va + i, hexs, asc))
    return b

def cstr(va, maxlen=200):
    off, _ = va2off(va)
    end = DATA.index(b"\0", off, off + maxlen)
    return DATA[off:end].decode("latin1")

def u32(va):
    off, _ = va2off(va)
    return struct.unpack_from("<I", DATA, off)[0]

if __name__ == "__main__":
    # argv: hex-VA [len] | str:hex-VA | u32:hex-VA
    for a in sys.argv[1:]:
        if a.startswith("str:"):
            va = int(a[4:], 16)
            print("str 0x%08x = %r" % (va, cstr(va)))
        elif a.startswith("u32:"):
            va = int(a[4:], 16)
            print("u32 0x%08x = 0x%08x" % (va, u32(va)))
        else:
            parts = a.split(":")
            va = int(parts[0], 16)
            n = int(parts[1]) if len(parts) > 1 else 64
            dump(va, n)
