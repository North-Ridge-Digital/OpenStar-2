"""List every function with C++ try/catch blocks in a VC10 x86 image (FuncInfo via __ehhandler stubs)."""
import struct, sys, re
path, pdbsyms = sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else None
d = open(path, 'rb').read()
pe = struct.unpack_from('<I', d, 0x3c)[0]
nsec = struct.unpack_from('<H', d, pe + 6)[0]; opt = struct.unpack_from('<H', d, pe + 20)[0]
base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
secs = []
for i in range(nsec):
    o = pe + 24 + opt + 40 * i
    name = d[o:o + 8].rstrip(b'\0'); vs, va, rs, ra = struct.unpack_from('<IIII', d, o + 8); secs.append((name, va, vs, ra, rs))
def rd(va, n):
    rva = va - base
    for name, sva, svs, sra, srs in secs:
        if sva <= rva < sva + max(svs, 1): return d[sra + rva - sva:sra + rva - sva + n]
    return None
text = [s for s in secs if s[0] == b'.text'][0]
tdata = d[text[3]:text[3] + text[4]]
for m in re.finditer(rb'\x55\x8b\xec\x6a\xff\x68(....)\x64\xa1\x00\x00\x00\x00', tdata, re.S):
    fva = base + text[1] + m.start()
    stub = struct.unpack('<I', m.group(1))[0]
    s = rd(stub, 0x40)
    if not s: continue
    fi = None
    for c in [x.start() for x in re.finditer(b'\xb8', s)]:
        v = struct.unpack('<I', s[c + 1:c + 5])[0]
        b = rd(v, 36)
        if b and struct.unpack('<I', b[:4])[0] in (0x19930520, 0x19930521, 0x19930522):
            fi = (v, struct.unpack('<9I', b)); break
    if not fi or fi[1][3] == 0: continue
    print('function %#x funcinfo %#x tryblocks %d' % (fva, fi[0], fi[1][3]))
    for t in range(fi[1][3]):
        tb = struct.unpack('<5I', rd(fi[1][4] + 20 * t, 20))
        print('  try states %d..%d catchHigh %d' % (tb[0], tb[1], tb[2]))
        for k in range(tb[3]):
            ht = struct.unpack('<4i', rd(tb[4] + 16 * k, 16))
            name = rd(ht[1] + 8, 60).split(b'\0')[0].decode() if ht[1] else '...'
            print('    catch adj=%#x %s disp=%d handler=%#x' % (ht[0] & 0xffffffff, name, ht[2], ht[3] & 0xffffffff))
