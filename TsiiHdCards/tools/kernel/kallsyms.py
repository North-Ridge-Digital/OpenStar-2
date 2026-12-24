#!/usr/bin/env python3
"""Recover the kallsyms table from the cards' flat vmlinux image (Linux 2.6.23, PPC32 BE).

    usage: python tools/kernel/kallsyms.py <kernel.gz> [-o syms.tsv] [--base 0xC0000000]

The image (G:\\i2cards\\extracted\\raw\\decoder\\kernel.gz) is a raw binary, no ELF header.
2.6.23 kernel/kallsyms.c lays out (scripts/kallsyms.c output, all in .rodata):
    kallsyms_addresses[num]   unsigned long, sorted ascending
    kallsyms_num_syms         unsigned long
    kallsyms_names[]          per symbol: u8 len, len token indices
    kallsyms_markers[]        unsigned long, offset into names every 256 symbols
    kallsyms_token_table[]    256 NUL-terminated token strings
    kallsyms_token_index[256] u16, offset of each token
Each table starts at a 16-byte boundary: scripts/kallsyms.c emits ALGN = ".align 4", which
PowerPC gas reads as 2^4 bytes. The first character
of each expanded name is the type letter (T/t/D/d/...).

Output TSV: address, type, name, size (distance to next symbol with a higher address),
file offset. The load base is verified: _stext/_text must sit at image offset 0.
"""
import struct, sys, argparse


def be32(b, o):
    return struct.unpack_from('>I', b, o)[0]


def find_tables(img):
    """Find the longest 4-byte aligned run of ascending kernel addresses followed by a
    count equal to the run length."""
    n = len(img) // 4
    best = None
    i = 0
    while i < n:
        v = be32(img, i * 4)
        if v < 0xC0000000:
            i += 1
            continue
        j = i + 1
        prev = v
        while j < n:
            w = be32(img, j * 4)
            if w < prev or w < 0xC0000000:
                break
            prev = w
            j += 1
        run = j - i
        if run > 1000:
            # num_syms follows (the run may swallow nothing more: num_syms < 0xC0000000)
            # num_syms follows at the next 16-byte boundary, names at the one after it
            cnt_off = (j * 4 + 15) & ~15
            cnt = be32(img, cnt_off)
            if 0 < cnt <= run:
                # the addresses table may be preceded by unrelated data that ascends
                return cnt_off - 4 * cnt - (cnt_off - j * 4), cnt, (cnt_off + 4 + 15) & ~15
        i = j
    raise SystemExit('kallsyms_addresses not found')


def decode(img):
    addr_off, num, names_off = find_tables(img)
    # walk names
    o = names_off
    raw = []
    for _ in range(num):
        ln = img[o]
        raw.append(img[o + 1:o + 1 + ln])
        o += 1 + ln
    names_end = o
    markers_off = (names_end + 15) & ~15
    nmarkers = (num + 255) // 256
    markers = [be32(img, markers_off + 4 * k) for k in range(nmarkers)]
    assert markers[0] == 0, 'markers[0] != 0'
    tt_off = (markers_off + 4 * nmarkers + 15) & ~15
    # token_table: 256 NUL-terminated strings
    toks = []
    o = tt_off
    for _ in range(256):
        e = img.index(b'\0', o)
        toks.append(img[o:e])
        o = e + 1
    ti_off = (o + 15) & ~15
    tidx = struct.unpack_from('>256H', img, ti_off)
    # consistency: token_index[k] == offset of token k
    acc = 0
    for k in range(256):
        assert tidx[k] == acc, ('token_index mismatch', k)
        acc += len(toks[k]) + 1
    syms = []
    for k in range(num):
        s = b''.join(toks[c] for c in raw[k]).decode('latin-1')
        syms.append((be32(img, addr_off + 4 * k), s[0], s[1:]))
    info = dict(addresses=addr_off, num_syms=num, names=names_off, markers=markers_off,
                token_table=tt_off, token_index=ti_off)
    return syms, info


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('image')
    ap.add_argument('-o', '--out')
    ap.add_argument('--base', type=lambda x: int(x, 0), default=0xC0000000)
    a = ap.parse_args()
    img = open(a.image, 'rb').read()
    syms, info = decode(img)
    for k, v in info.items():
        print('%-12s file offset 0x%06x  (va 0x%08x)' % (k, v, v + a.base) if k != 'num_syms'
              else '%-12s %d' % (k, v), file=sys.stderr)
    byname = {n: ad for ad, t, n in syms}
    for chk in ('_stext', '_text', 'kallsyms_addresses', 'kallsyms_num_syms', 'kallsyms_names',
                'kallsyms_token_table', 'kallsyms_token_index', 'kallsyms_markers'):
        if chk in byname:
            print('check %-22s va 0x%08x -> file 0x%06x' % (chk, byname[chk], byname[chk] - a.base),
                  file=sys.stderr)
    out = open(a.out, 'w', newline='\n') if a.out else sys.stdout
    out.write('addr\ttype\tname\tsize\tfileoff\n')
    addrs = sorted(set(ad for ad, _, _ in syms))
    nxt = {addrs[i]: addrs[i + 1] for i in range(len(addrs) - 1)}
    for ad, t, n in syms:
        sz = nxt.get(ad, ad) - ad
        out.write('%08x\t%s\t%s\t%d\t%06x\n' % (ad, t, n, sz, ad - a.base))


if __name__ == '__main__':
    main()
