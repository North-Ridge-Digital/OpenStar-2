#!/usr/bin/env python3
"""Compare reconstructed board functions (rebuilt ELF objects) with the cards' flat kernel
image, function by function: callees, string literals, references to functions, and
immediate constants (including DCR/SPR numbers).

    usage: python tools/kernel/objcmp.py <kernel.gz> <syms.tsv> <obj.o>... [--md out.md] [--json out.json]

The original side comes from tools/kernel/flatdis.py (kallsyms + capstone over the flat
image). The rebuilt side reads the ELF relocations: R_PPC_REL24 gives callees,
R_PPC_ADDR16_HA/LO/HI give string and data references, everything else is decoded the
same way as flatdis does.

Inlining: gcc 4.2 inlined some static helpers into their only caller (e.g.
dash31_setup_hoses into dash31_setup_arch). For a rebuilt function, the facts of every
local callee that has no kallsyms entry in the original are merged into the caller
(recursively), so both sides describe the same code.

Constant comparison: the set of immediates with |v| >= 8 plus every DCR/SPR number.
Small values (loop counters, flags, offsets) are not compared; they depend on register
allocation and struct layout, not on the reconstruction.
"""
import argparse, collections, json, os, sys

import capstone
from capstone import ppc as P
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from flatdis import Image  # noqa: E402

R_PPC_ADDR16_LO, R_PPC_ADDR16_HI, R_PPC_ADDR16_HA, R_PPC_REL24 = 4, 5, 6, 10
R_PPC_ADDR32 = 1
# gcc 14 emits these helpers out of line or calls them where gcc 4.2 did not
# linker-script symbols are in kallsyms but are addresses, not functions
LINKER_SYMS = {'_stext', '_etext', '_sinittext', '_einittext', '_edata', '_end', '_start'}
IGNORE_CALLS = {'_savegpr_29', '_restgpr_29_x', 'memset', 'memcpy'}


def is_interesting(c):
    return isinstance(c, (str, tuple)) or abs(c) >= 8


class Obj:
    def __init__(self, path):
        self.path = path
        f = open(path, 'rb')
        self.elf = ELFFile(f)
        self.secs = {i: s for i, s in enumerate(self.elf.iter_sections())}
        self.symtab = self.elf.get_section_by_name('.symtab')
        self.syms = list(self.symtab.iter_symbols())
        self.relocs = collections.defaultdict(dict)   # secidx -> {offset: (type, sym, addend)}
        for s in self.elf.iter_sections():
            if isinstance(s, RelocationSection):
                tgt = s['sh_info']
                for r in s.iter_relocations():
                    self.relocs[tgt][r['r_offset']] = (r['r_info_type'], self.syms[r['r_info_sym']],
                                                     r['r_addend'])
        self.funcs = {}
        for sym in self.syms:
            if sym['st_info']['type'] == 'STT_FUNC' and sym['st_size']:
                self.funcs[sym.name] = sym
        self.md = capstone.Cs(capstone.CS_ARCH_PPC, capstone.CS_MODE_32 | capstone.CS_MODE_BIG_ENDIAN)
        self.md.detail = True

    def target(self, sym, addend):
        """Describe a relocation target: ('call'|'str'|'fn'|'data', value)."""
        if sym['st_info']['type'] == 'STT_SECTION':
            sec = self.secs[sym['st_shndx']]
            off = addend
            name = sec.name
        else:
            if sym['st_shndx'] in ('SHN_UNDEF', 'SHN_COMMON', 'SHN_ABS'):
                return ('data', sym.name)
            sec = self.secs[sym['st_shndx']]
            off = sym['st_value'] + addend
            name = sec.name
            if sym['st_info']['type'] == 'STT_FUNC' and addend == 0:
                return ('fn', sym.name)
        if name.startswith('.rodata') and sec['sh_type'] != 'SHT_NOBITS':
            d = sec.data()
            e = d.find(b'\0', off)
            s = d[off:e]
            if e > off and all(32 <= c < 127 or c in (9, 10) for c in s) and len(s) >= 2:
                return ('str', s.decode('ascii'))
        if name.startswith(('.text', '.init.text', '.exit.text')):
            for fs in self.funcs.values():
                if fs['st_shndx'] == sym['st_shndx'] and fs['st_value'] == off:
                    return ('fn', fs.name)
        return ('data', '%s+0x%x' % (name, off))

    def facts(self, name):
        sym = self.funcs[name]
        sidx = sym['st_shndx']
        sec = self.secs[sidx]
        a0 = sym['st_value']
        code = sec.data()[a0:a0 + sym['st_size']]
        rel = self.relocs.get(sidx, {})
        calls, strings, fnrefs, data, consts = [], [], [], [], []
        hi = {}
        for ins in self.md.disasm(code, a0):
            m, ops = ins.mnemonic, ins.operands
            r = rel.get(ins.address) or rel.get(ins.address + 2)
            if r:
                typ, rsym, add = r
                kind, val = self.target(rsym, add)
                if typ == R_PPC_REL24:
                    calls.append(val + ('' if m == 'bl' else ' (tail)'))
                elif typ in (R_PPC_ADDR16_LO, R_PPC_ADDR16_HA, R_PPC_ADDR16_HI):
                    if typ != R_PPC_ADDR16_LO:
                        pass        # count each reference once, at its low half
                    elif kind == 'str' and not (len(ops) == 2 and ops[1].type == P.PPC_OP_MEM):
                        strings.append(val)
                    elif kind == 'fn':
                        fnrefs.append(val)
                    else:
                        data.append(val)
                if ops and ops[0].type == P.PPC_OP_REG:
                    hi.pop(ops[0].reg, None)
                continue
            if m in ('bl', 'b') and ops and ops[0].type == P.PPC_OP_IMM:
                t = ops[0].imm
                if not (a0 <= t < a0 + sym['st_size']):
                    for fs in self.funcs.values():
                        if fs['st_shndx'] == sidx and fs['st_value'] == t:
                            calls.append(fs.name + ('' if m == 'bl' else ' (tail)'))
                continue
            if m == 'lis' and len(ops) == 2:
                hi[ops[0].reg] = (ops[1].imm & 0xFFFF) << 16
                continue
            if m in ('addi', 'la', 'ori', 'addic') and len(ops) == 3 and ops[1].type == P.PPC_OP_REG \
                    and ops[1].reg in hi and ops[2].type == P.PPC_OP_IMM:
                lo = ops[2].imm
                v = hi[ops[1].reg] | (lo & 0xFFFF) if m == 'ori' else \
                    (hi[ops[1].reg] + (lo if lo < 0x8000 else lo - 0x10000 if lo < 0x10000 else lo)) & 0xFFFFFFFF
                consts.append(v)
                hi.pop(ops[1].reg, None)
                continue
            if m == 'li' and len(ops) == 2 and ops[1].type == P.PPC_OP_IMM:
                consts.append(ops[1].imm)
            elif m in ('cmpwi', 'cmplwi') and ops and ops[-1].type == P.PPC_OP_IMM:
                consts.append(ops[-1].imm)
            elif m.startswith(('mfdcr', 'mtdcr')):
                consts += [('dcr', op.imm) for op in ops if op.type == P.PPC_OP_IMM]
            elif m in ('mfspr', 'mtspr'):
                consts += [('spr', op.imm) for op in ops if op.type == P.PPC_OP_IMM]
            if ops and ops[0].type == P.PPC_OP_REG and m not in ('stw', 'stb', 'sth', 'stwu', 'cmpw', 'cmplw', 'cmpwi', 'cmplwi', 'mtctr', 'mtlr'):
                hi.pop(ops[0].reg, None)
        return dict(calls=calls, strings=strings, fnrefs=fnrefs, data=data, consts=consts)


def norm_const(c):
    if isinstance(c, tuple):
        return '%s:0x%x' % c
    if isinstance(c, str):
        return c
    return c & 0xFFFFFFFF


def orig_facts(img, name):
    f = img.facts(name)
    fnrefs = [d for d in f['data'] if not d.startswith(('0x', 'bss:')) and '+' not in d]
    consts = []
    for c in f['consts']:
        if isinstance(c, str):              # 'spr:0x134'
            k, v = c.split(':')
            consts.append((k, int(v, 16)))
        else:
            consts.append(c)
    # out-of-image addresses (MMIO, PCI windows) are constants in both builds
    return dict(calls=f['calls'], strings=f['strings'], fnrefs=fnrefs, consts=consts,
                addr=f['addr'], size=f['size'])


def merged(obj, name, orig_names, seen=None):
    seen = seen or set()
    seen.add(name)
    f = obj.facts(name)
    out = {k: list(v) for k, v in f.items()}
    out['inlined'] = []
    calls = []
    for c in f['calls']:
        cn = c.replace(' (tail)', '')
        if cn in obj.funcs and cn not in orig_names and cn not in seen:
            sub = merged(obj, cn, orig_names, seen)
            out['inlined'].append(cn)
            out['inlined'] += sub.pop('inlined')
            for k in ('calls', 'strings', 'fnrefs', 'data', 'consts'):
                if k == 'calls':
                    calls += sub[k]
                else:
                    out[k] += sub[k]
        else:
            calls.append(c)
    out['calls'] = calls
    return out


def cmp_lists(a, b):
    ca, cb = collections.Counter(a), collections.Counter(b)
    return sorted((ca - cb).elements(), key=str), sorted((cb - ca).elements(), key=str)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('image')
    ap.add_argument('syms')
    ap.add_argument('objs', nargs='+')
    ap.add_argument('--md')
    ap.add_argument('--json')
    a = ap.parse_args()
    img = Image(a.image, a.syms)
    orig_names = set(img.byname)
    rows = []
    for op in a.objs:
        obj = Obj(op)
        for name in sorted(obj.funcs, key=lambda n: (obj.funcs[n]['st_shndx'], obj.funcs[n]['st_value'])):
            if name not in orig_names:
                continue                     # inlined in the original, merged into its caller
            o = orig_facts(img, name)
            r = merged(obj, name, orig_names)
            # an undefined symbol whose address is taken is a function when the original
            # has it in kallsyms (text only); everything else stays data
            r['fnrefs'] += [d for d in r['data'] if d in orig_names and d not in LINKER_SYMS]
            rc = [c for c in r['calls'] if c.replace(' (tail)', '') not in IGNORE_CALLS]
            oc = [c for c in o['calls'] if c.replace(' (tail)', '') not in IGNORE_CALLS]
            # tail calls: compare the callee, not the call kind
            rc = [c.replace(' (tail)', '') for c in rc]
            oc = [c.replace(' (tail)', '') for c in oc]
            cm, cx = cmp_lists(oc, rc)
            sm, sx = cmp_lists(o['strings'], r['strings'])
            fm, fx = cmp_lists(set(o['fnrefs']), set(r['fnrefs']))
            ko = set(norm_const(c) for c in o['consts'] if is_interesting(c))
            kr = set(norm_const(c) for c in r['consts'] if is_interesting(c))
            km, kx = sorted(ko - kr, key=str), sorted(kr - ko, key=str)
            rows.append(dict(obj=os.path.basename(op), name=name, addr=o['addr'], size=o['size'],
                             inlined=r['inlined'],
                             calls=[len(oc), len(rc), cm, cx], strings=[len(o['strings']), len(r['strings']), sm, sx],
                             fnrefs=[len(set(o['fnrefs'])), len(set(r['fnrefs'])), fm, fx],
                             consts=[len(ko), len(kr), km, kx],
                             ok=not (cm or cx or sm or sx or fm or fx or km or kx),
                             setok=(set(oc) == set(rc) and set(o['strings']) == set(r['strings'])
                                    and not (fm or fx or km or kx))))
    if a.json:
        json.dump(rows, open(a.json, 'w', newline='\n'), indent=1, default=str)
    lines = ['| function | orig addr | inlined (rebuilt) | callees o/r | strings o/r | fn refs o/r | consts o/r | differences |',
             '|---|---|---|---|---|---|---|---|']
    for r in rows:
        diffs = []
        for k in ('calls', 'strings', 'fnrefs', 'consts'):
            mi, ex = r[k][2], r[k][3]
            if mi:
                diffs.append('%s only in original: %s' % (k, ', '.join(json.dumps(x) if isinstance(x, str) else hex(x) if isinstance(x, int) else str(x) for x in mi)))
            if ex:
                diffs.append('%s only in rebuild: %s' % (k, ', '.join(json.dumps(x) if isinstance(x, str) else hex(x) if isinstance(x, int) else str(x) for x in ex)))
        lines.append('| %s | %s | %s | %d/%d | %d/%d | %d/%d | %d/%d | %s |' % (
            r['name'], r['addr'], ', '.join(r['inlined']) or '-', r['calls'][0], r['calls'][1],
            r['strings'][0], r['strings'][1], r['fnrefs'][0], r['fnrefs'][1], r['consts'][0], r['consts'][1],
            'match' if r['ok'] else ('same set (counts differ): ' if r['setok'] else '')
            + '<br>'.join(diffs).replace('|', '\\|')))
    n_ok = sum(r['ok'] for r in rows)
    n_set = sum(r['setok'] and not r['ok'] for r in rows)
    summary = ('%d functions compared: %d match on all four; %d have the same callees and strings '
               'but different counts; %d differ' % (len(rows), n_ok, n_set, len(rows) - n_ok - n_set))
    text = '\n'.join(lines) + '\n\n' + summary + '\n'
    if a.md:
        open(a.md, 'w', newline='\n').write(text)
    print(text)


if __name__ == '__main__':
    main()
