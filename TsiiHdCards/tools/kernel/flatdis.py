#!/usr/bin/env python3
"""Disassemble functions of the cards' flat vmlinux image (raw PPC32 BE, VA 0xC0000000 at
file offset 0) by kallsyms name, and summarise each one as callees, string literals,
data references and immediate constants -- the same facts tools/kernel/objfacts.py
extracts from a rebuilt ELF object, so that the two can be compared.

    usage: python tools/kernel/flatdis.py <kernel.gz> <syms.tsv> [--asm] NAME|0xADDR ...
           python tools/kernel/flatdis.py <kernel.gz> <syms.tsv> --json out.json NAME ...

syms.tsv comes from tools/kernel/kallsyms.py. Requires capstone (pip install capstone).

Address recovery is a straight-line register tracker: `lis rX,hi` followed by
`addi/la/ori rY,rX,lo` or a load/store `d(rX)` gives an absolute address. The tracker is
reset at branch targets only for the register written, which is enough for gcc 4.2's
code (the pair is almost always adjacent or a few instructions apart).
"""
import argparse, json, struct, sys

import capstone
from capstone import ppc as P

BASE = 0xC0000000


class Image:
    def __init__(self, path, syms):
        self.b = open(path, 'rb').read()
        self.syms = []      # (addr, type, name, size)
        for ln in open(syms):
            if ln.startswith('addr\t'):
                continue
            a, t, n, sz, _ = ln.rstrip('\n').split('\t')
            self.syms.append((int(a, 16), t, n, int(sz)))
        self.byname = {}
        for a, t, n, sz in self.syms:
            self.byname.setdefault(n, (a, sz))
        self.addrs = sorted(set(a for a, _, _, _ in self.syms))
        self.at = {}
        for a, t, n, sz in self.syms:
            self.at.setdefault(a, n)
        e = self.byname.get('_etext')
        self.etext = e[0] if e else None
        self.sinit = self.byname['_sinittext'][0]
        self.einit = self.byname['_einittext'][0]
        self.md = capstone.Cs(capstone.CS_ARCH_PPC, capstone.CS_MODE_32 | capstone.CS_MODE_BIG_ENDIAN)
        self.md.detail = True

    def inimg(self, va):
        return BASE <= va < BASE + len(self.b)

    def is_text(self, va):
        return BASE <= va < self.etext or self.sinit <= va < self.einit

    def name_of(self, va):
        if va in self.at:
            return self.at[va]
        import bisect
        i = bisect.bisect_right(self.addrs, va) - 1
        if i >= 0:
            return '%s+0x%x' % (self.at[self.addrs[i]], va - self.addrs[i])
        return '0x%08x' % va

    def cstr(self, va, maxlen=512):
        """NUL-terminated printable string at va, else None."""
        if not self.inimg(va) or self.is_text(va):
            return None
        o = va - BASE
        e = self.b.find(b'\0', o, o + maxlen)
        if e < 0 or e == o:
            return None
        s = self.b[o:e]
        if all(32 <= c < 127 or c in (9, 10) for c in s) and len(s) >= 2:
            return s.decode('ascii')
        return None

    def u32(self, va):
        return struct.unpack_from('>I', self.b, va - BASE)[0]

    def resolve(self, key):
        if key.startswith('0x'):
            a = int(key, 16)
            n = self.at.get(a, key)
            return a, self.byname.get(n, (a, 0))[1], n
        a, sz = self.byname[key]
        return a, sz, key

    def facts(self, key, want_asm=False):
        a, sz, name = self.resolve(key)
        code = self.b[a - BASE:a - BASE + sz]
        hi = {}            # reg -> upper value from lis
        calls, strings, data, consts, asm = [], [], [], [], []
        for ins in self.md.disasm(code, a):
            m = ins.mnemonic
            ops = ins.operands
            if want_asm:
                asm.append('%08x  %-8s %s' % (ins.address, m, ins.op_str))
            if m in ('bl', 'b') and ops and ops[0].type == P.PPC_OP_IMM:
                t = ops[0].imm
                if m == 'bl' or not (a <= t < a + sz):
                    calls.append(self.name_of(t) + ('' if m == 'bl' else ' (tail)'))
                continue
            if m == 'lis' and len(ops) == 2:
                hi[ops[0].reg] = (ops[1].imm & 0xFFFF) << 16
                continue
            # addi/la rY,rX,lo ; ori rY,rX,lo
            if m in ('addi', 'la', 'ori', 'addic') and len(ops) == 3 and ops[1].type == P.PPC_OP_REG \
                    and ops[1].reg in hi and ops[2].type == P.PPC_OP_IMM:
                lo = ops[2].imm
                if m == 'ori':
                    v = hi[ops[1].reg] | (lo & 0xFFFF)
                else:
                    v = (hi[ops[1].reg] + (lo if lo < 0x8000 else lo - 0x10000 if lo < 0x10000 else lo)) & 0xFFFFFFFF
                self._ref(v, strings, data, consts)
                if ops[0].reg == ops[1].reg:
                    hi.pop(ops[0].reg, None)
                continue
            if len(ops) == 2 and ops[1].type == P.PPC_OP_MEM and ops[1].mem.base in hi:
                d = ops[1].mem.disp
                v = (hi[ops[1].mem.base] + d) & 0xFFFFFFFF
                self._ref(v, strings, data, consts, mem=True)
                if ops[0].type == P.PPC_OP_REG and ops[0].reg == ops[1].mem.base and m.startswith('l'):
                    hi.pop(ops[0].reg, None)
                continue
            if m == 'li' and len(ops) == 2 and ops[1].type == P.PPC_OP_IMM:
                consts.append(ops[1].imm)
            elif m in ('cmpwi', 'cmplwi') and ops and ops[-1].type == P.PPC_OP_IMM:
                consts.append(ops[-1].imm)
            elif m in ('mfdcr', 'mtdcr') or m.startswith('mfdcr') or m.startswith('mtdcr'):
                for op in ops:
                    if op.type == P.PPC_OP_IMM:
                        consts.append(('dcr', op.imm))
            elif m in ('mfspr', 'mtspr'):
                for op in ops:
                    if op.type == P.PPC_OP_IMM:
                        consts.append(('spr', op.imm))
            # any other write to a tracked register forgets it
            if ops and ops[0].type == P.PPC_OP_REG and m not in ('stw', 'stb', 'sth', 'stwu', 'cmpw', 'cmplw', 'cmpwi', 'cmplwi', 'mtctr', 'mtlr'):
                hi.pop(ops[0].reg, None)
        r = dict(name=name, addr='0x%08x' % a, size=sz, calls=calls, strings=strings,
                 data=data, consts=[c if isinstance(c, int) else '%s:0x%x' % c for c in consts])
        if want_asm:
            r['asm'] = asm
        return r

    def _ref(self, v, strings, data, consts, mem=False):
        s = None if mem else self.cstr(v)
        if s is not None:
            strings.append(s)
        elif self.inimg(v):
            data.append(self.name_of(v) if self.is_text(v) else '0x%08x' % v)
        elif BASE + len(self.b) <= v < BASE + 0x400000:
            data.append('bss:0x%08x' % v)     # past the image end: .bss (not in the image)
        else:
            consts.append(v)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('image')
    ap.add_argument('syms')
    ap.add_argument('names', nargs='+')
    ap.add_argument('--asm', action='store_true')
    ap.add_argument('--json')
    a = ap.parse_args()
    img = Image(a.image, a.syms)
    out = [img.facts(n, a.asm) for n in a.names]
    if a.json:
        json.dump(out, open(a.json, 'w'), indent=1)
        return
    for f in out:
        print('== %s @ %s size %d' % (f['name'], f['addr'], f['size']))
        print('  calls  :', ', '.join(f['calls']))
        for s in f['strings']:
            print('  string :', json.dumps(s))
        print('  data   :', ', '.join(f['data']))
        print('  consts :', ', '.join(hex(c) if isinstance(c, int) else c for c in f['consts']))
        for l in f.get('asm', []):
            print('   ', l)


if __name__ == '__main__':
    main()
