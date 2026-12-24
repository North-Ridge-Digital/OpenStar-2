#!/usr/bin/env python3
"""tsii_callcmp.py - per-function comparison of the tsii.x reconstruction with the original.

For every function claimed by an address comment in src/ppc/apps/tsii (see
tools/tsii_funcmap.py) the matching function of the rebuilt objects (cross g++ -O0, ELF32
big-endian relocatable .o files) is located by its demangled name (overloads by parameter
count, constructor/destructor variants by the [C2, C1] / [D0, D1, D2] tags) and compared on
  libc   direct calls to unmangled imports (open, read, printf, ...)    must match
  app    calls to other claimed (reconstructed) functions               must match
  str    string literals referenced                                     must match
  cxx    calls to mangled library imports (libstdc++/boost .so)         info only: the
         rebuild uses gcc 14 headers, so std::string/iostream helpers differ
Calls to header-template instantiations are ignored on both sides.

Original side: decomp_native/tsii/tsii_funcinfo.json (tools/ida_funcinfo.py).
Rebuilt side: the .o files, parsed directly (R_PPC_REL24 = calls, R_PPC_ADDR16_LO into
.rodata* = string literals); names demangled with c++filt.

usage (WSL): python3 tools/tsii_callcmp.py OBJDIR [--tsv OUT] [--cxxfilt powerpc-linux-gnu-c++filt]
"""
import argparse
import glob
import json
import os
import re
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'src', 'ppc', 'apps', 'tsii')
TEXT_LO, TEXT_HI = 0x100070f4, 0x10040b54
COMMENT = re.compile(r'/\*\s*(0x[0-9a-fA-F]{8}(?:\s*,\s*0x[0-9a-fA-F]{8})*)\s+([^*\[]*?)\s*(\[[^\]]*\])?\s*(?:--.*)?(?:\*/|$)')
MINSTR = 3      # IDA's string list starts at 4 characters
ALIASES = {'__strtol_internal': 'strtol', '__isoc23_strtol': 'strtol', '__isoc99_sscanf': 'sscanf',
           '__isoc23_sscanf': 'sscanf', '__nldbl_printf': 'printf', '__nldbl_sscanf': 'sscanf',
           '__nldbl_sprintf': 'sprintf', '__nldbl_fprintf': 'fprintf', '__nldbl_snprintf': 'snprintf',
           '__xstat': 'stat', '__fcntl_time64': 'fcntl', '__time64': 'time', '__gmtime64': 'gmtime',
           '__localtime64': 'localtime', '__gettimeofday64': 'gettimeofday',
           '__nanosleep64': 'nanosleep', '__clock_gettime64': 'clock_gettime', '__stat64_time64': 'stat'}


def alias(n):
    """glibc 2.6 vs 2.41 spellings of the same call (redirects of time64, C23, long double
    and inline stat wrappers)"""
    return ALIASES.get(n, n)


IGNORE_IMPORTS = {'__cxa_allocate_exception', '__cxa_throw', '__cxa_begin_catch', '__cxa_end_catch',
                  '__cxa_rethrow', '__cxa_free_exception', '_Unwind_Resume', '__gxx_personality_v0',
                  '__cxa_call_unexpected', '__cxa_guard_acquire', '__cxa_guard_release',
                  '__cxa_guard_abort', '__cxa_atexit', 'atexit', '__assert_fail',
                  '__stack_chk_fail', '__dso_handle', 'abort'}


# --------------------------------------------------------------------------- claims
def split_name(text):
    """'tsii::Msg::create(uint16_t, uint16_t)' -> ('tsii::Msg::create', 2)"""
    text = text.strip()
    p = text.find('(')
    if p < 0:
        return text.split()[-1] if text else '', None
    name = text[:p].split()[-1] if text[:p].split() else ''
    depth, args, cur = 0, [], ''
    for ch in text[p + 1:]:
        if ch == '(' or ch == '<':
            depth += 1
        elif ch == ')' and depth == 0:
            break
        elif ch == ')' or ch == '>':
            depth -= 1
        if ch == ',' and depth == 0:
            args.append(cur); cur = ''
        else:
            cur += ch
    if cur.strip() and cur.strip() != 'void':
        args.append(cur)
    return name, len(args)


def load_claims():
    """Claims as resolved by tools/tsii_funcmap.py (one per address)."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import tsii_funcmap
    raw, _ = tsii_funcmap.load_claims()
    claims = {}
    for a, (tag, text, rel) in raw.items():
        vm = re.search(r'\[([CD][012](?:\s*,\s*[CD][012])*)\]', text)
        variants = [v.strip() for v in vm.group(1).split(',')] if vm else []
        name, nargs = split_name(text.split(' -- ')[0])
        unit = tsii_funcmap.unit_of(a)[0] or ''
        claims[a] = dict(name=name, nargs=nargs, tag=tag, file=rel, unit=os.path.splitext(unit)[0],
                         variant=None, variants=variants)
    # variant of each address = its position in the comment's address list
    for path in sorted(glob.glob(os.path.join(SRC, '*.h')) + glob.glob(os.path.join(SRC, '*.cpp'))):
        for line in open(path, encoding='utf-8', errors='replace'):
            m = re.search(r'/\*\s*(0x[0-9a-fA-F]{8}(?:\s*(?:,|/)\s*0x[0-9a-fA-F]{8})+)', line)
            if not m:
                continue
            addrs = [int(x, 16) for x in re.findall(r'0x[0-9a-fA-F]{8}', m.group(1))]
            for i, x in enumerate(addrs):
                c = claims.get(x)
                if c and c['variants'] and i < len(c['variants']) and c['variant'] is None:
                    c['variant'] = c['variants'][i]
    return claims


# --------------------------------------------------------------------------- ELF
class Obj:
    def __init__(self, path):
        d = open(path, 'rb').read()
        self.path = path
        assert d[:4] == b'\x7fELF' and d[4] == 1 and d[5] == 2, path
        shoff, = struct.unpack_from('>I', d, 0x20)
        shentsize, shnum, shstrndx = struct.unpack_from('>HHH', d, 0x2e)
        self.sh = []
        for i in range(shnum):
            name, typ, flags, addr, off, size, link, info, align, entsize = \
                struct.unpack_from('>10I', d, shoff + i * shentsize)
            self.sh.append(dict(name=name, type=typ, off=off, size=size, link=link, info=info,
                                entsize=entsize))
        strtab = self.sh[shstrndx]
        for s in self.sh:
            s['name'] = self._str(d, strtab['off'] + s['name'])
            s['data'] = d[s['off']:s['off'] + s['size']] if s['type'] != 8 else b''
        self.syms = []
        for s in self.sh:
            if s['type'] == 2:
                st = self.sh[s['link']]
                for i in range(s['size'] // 16):
                    nm, val, size, info, other, shndx = struct.unpack_from('>IIIBBH', s['data'], i * 16)
                    self.syms.append(dict(name=self._str(d, st['off'] + nm), value=val, size=size,
                                          type=info & 15, bind=info >> 4, shndx=shndx))
        self.relocs = {}   # section index -> [(offset, type, symidx, addend)]
        for s in self.sh:
            if s['type'] == 4:
                lst = self.relocs.setdefault(s['info'], [])
                for i in range(s['size'] // 12):
                    off, info, add = struct.unpack_from('>IIi', s['data'], i * 12)
                    lst.append((off, info & 0xff, info >> 8, add))

    @staticmethod
    def _str(d, o):
        return d[o:d.index(b'\0', o)].decode('latin-1')

    def cstring(self, shndx, off):
        data = self.sh[shndx]['data']
        if off >= len(data):
            return None
        end = data.find(b'\0', off)
        s = data[off:end if end >= 0 else len(data)]
        try:
            t = s.decode('ascii')
        except UnicodeDecodeError:
            return None
        return t if t and all(32 <= ord(c) < 127 or c in '\n\t\r' for c in t) else None

    def functions(self):
        for sym in self.syms:
            if sym['type'] == 2 and 0 < sym['shndx'] < 0xff00 and sym['size']:
                calls, strs = [], []
                for off, typ, si, add in self.relocs.get(sym['shndx'], []):
                    if not sym['value'] <= off < sym['value'] + sym['size']:
                        continue
                    tgt = self.syms[si]
                    if typ in (10, 18):             # R_PPC_REL24, R_PPC_PLTREL24
                        insn = struct.unpack_from('>I', self.sh[sym['shndx']]['data'], off)[0]
                        if not insn & 1:            # 'b' (tail jump), not 'bl'
                            continue
                        if tgt['type'] == 3:        # section symbol: local call
                            nm = self.sym_at(tgt['shndx'], add + 0)
                        else:
                            nm = tgt['name']
                        calls.append((nm, tgt['shndx'] == 0))
                    elif typ == 4 and 0 < tgt['shndx'] < 0xff00 and \
                            self.sh[tgt['shndx']]['name'].startswith(('.rodata', '.data.rel.ro')):
                        s = self.cstring(tgt['shndx'], tgt['value'] + add)
                        if s is not None:
                            strs.append(s)
                        else:       # pointer table (e.g. trace callbacks): one level, as IDA
                            base = tgt['value'] + add
                            for o2, t2, si2, a2 in self.relocs.get(tgt['shndx'], []):
                                if t2 == 1 and base <= o2 < base + 0x40:
                                    t = self.syms[si2]
                                    if 0 < t['shndx'] < 0xff00 and \
                                            self.sh[t['shndx']]['name'].startswith('.rodata'):
                                        s2 = self.cstring(t['shndx'], t['value'] + a2)
                                        if s2 is not None:
                                            strs.append('\0T' + s2)   # reached via a table
                relocated = {off for off, _, _, _ in self.relocs.get(sym['shndx'], [])}
                data = self.sh[sym['shndx']]['data']
                for off in range(sym['value'], sym['value'] + sym['size'], 4):
                    if off in relocated or off + 4 > len(data):
                        continue
                    insn = struct.unpack_from('>I', data, off)[0]
                    if insn >> 26 == 18 and insn & 3 == 1:      # bl, relative, resolved by gas
                        li = insn & 0x03fffffc
                        if li & 0x02000000:
                            li -= 0x04000000
                        calls.append((self.sym_at(sym['shndx'], off + li), False))
                yield sym['name'], calls, strs

    def sym_at(self, shndx, value):
        for s in self.syms:
            if s['shndx'] == shndx and s['value'] == value and s['type'] == 2:
                return s['name']
        return '<%s+%#x>' % (self.sh[shndx]['name'], value)


def demangle(names, cxxfilt):
    names = list(names)
    out = subprocess.run([cxxfilt], input='\n'.join(names), capture_output=True, text=True).stdout
    return dict(zip(names, out.split('\n')))


VARIANT = re.compile(r'(C[123]|D[012])E')


def variant_of(mangled):
    m = None
    for m in VARIANT.finditer(mangled):
        pass
    return m.group(1) if m else None


# --------------------------------------------------------------------------- main
def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('objdir')
    ap.add_argument('--funcinfo', default=os.path.join(ROOT, 'decomp_native', 'tsii', 'tsii_funcinfo.json'))
    ap.add_argument('--cxxfilt', default='powerpc-linux-gnu-c++filt')
    ap.add_argument('--tsv')
    args = ap.parse_args()

    claims = load_claims()
    twc_names = {c['name'] for c in claims.values() if c['tag'] == 'ext'}
    funcs = {f['start']: f for f in json.load(open(args.funcinfo))['functions']}

    # rebuilt functions
    rebuilt, defined = {}, set()
    for path in sorted(glob.glob(os.path.join(args.objdir, '*.o'))):
        o = Obj(path)
        for name, calls, strs in o.functions():
            rebuilt.setdefault(name, (os.path.splitext(os.path.basename(path))[0], calls, strs))
            defined.add(name)
    dm = demangle(set(rebuilt) | {c for _, cs, _ in rebuilt.values() for c, _ in cs}, args.cxxfilt)

    def key_of_demangled(d):
        name, n = split_name(d)
        for pre in ('tsii::', ):
            pass
        return name, n

    # index rebuilt by (qualified name, nargs)
    index = {}
    for mangled in rebuilt:
        name, n = key_of_demangled(dm.get(mangled, mangled))
        index.setdefault(name, []).append((n, mangled))

    def find(claim):
        cands = index.get(claim['name'], [])
        if not cands:   # partly qualified ("Class::method"): match the qualified suffix
            cands = [c for k, v in index.items() if k.endswith('::' + claim['name']) for c in v]
        if not cands:   # names written without class/namespace: look in the unit's object
            short = claim['name'].split('::')[-1]
            cands = [c for k, v in index.items() if k.split('::')[-1] == short for c in v]
            own = [c for c in cands if rebuilt[c[1]][0] == claim['unit']]
            cands = own or cands
        if claim['nargs'] is not None and len(set(n for n, _ in cands)) > 1:
            cands = [c for c in cands if c[0] == claim['nargs']]
        if claim['variant']:
            want = {'C2': ('C2',), 'C1': ('C1', 'C2'), 'D0': ('D0',), 'D1': ('D1', 'D2'),
                    'D2': ('D2',)}[claim['variant']]
            for w in want:
                c = [x for x in cands if variant_of(x[1]) == w]
                if c:
                    return c[0][1]
            return None
        return cands[0][1] if len(cands) == 1 else (cands[0][1] if cands else None)

    # claimed name of a rebuilt symbol / an original address (for 'app' calls)
    # rebuilt symbol -> original address, for every claim that was found
    sym2addr = {}
    for a, c in claims.items():
        if c['tag'] in ('impl', 'stub'):
            m = find(c)
            if m:
                sym2addr.setdefault(m, a)

    short_claimed = {c['name'].split('::')[-1] for c in claims.values()
                     if c['tag'] in ('impl', 'stub')} | twc_names

    def app_name_rebuilt(mangled):
        a = sym2addr.get(mangled)
        if a is not None:
            return claims[a]['name'].split('::')[-1]
        if mangled in twc_names:
            return mangled
        if mangled not in defined:
            return None
        nm, _ = split_name(dm.get(mangled, mangled))
        nm = nm.split('::')[-1]
        return nm if nm in short_claimed else None

    rows, ok, diff, missing = [], 0, 0, 0
    for a in sorted(claims):
        c = claims[a]
        if c['tag'] not in ('impl', 'stub'):
            continue
        f = funcs.get(a)
        if f is None:
            rows.append((a, c, 'NOFUNC', '', '')); missing += 1; continue
        ocalls = list(f['calls'])
        for x in f['calls']:
            g = funcs.get(x[0])
            if g and x[0] not in claims and g['end'] - g['start'] <= 0x80 and len(g['calls']) == 1 \
                    and g['calls'][0][1].startswith('.'):
                ocalls.append(g['calls'][0])        # e.g. glibc 2.6 inline stat() -> __xstat
        o_libc = {alias(x[1].lstrip('.')) for x in ocalls if x[1].startswith('.') and not x[1].startswith('._Z')} - IGNORE_IMPORTS
        o_cxx = {x[1].lstrip('.') for x in f['calls'] if x[1].startswith('._Z')}
        o_app = {claims[x[0]]['name'].split('::')[-1] for x in f['calls'] if x[0] in claims and claims[x[0]]['tag'] in ('impl', 'stub', 'ext')}
        o_str = {s[2] for s in f['strings'] if len(s[2]) > MINSTR}
        m = find(c)
        if m is None:
            rows.append((a, c, 'MISSING' if c['tag'] == 'impl' else 'STUB', '', '')); missing += 1; continue
        obj, calls, strs = rebuilt[m]
        if c['variant'] == 'D0':     # gcc >= 4.3: deleting dtor calls the complete one
            for n2, _ in list(calls):
                if n2 in rebuilt and variant_of(n2) in ('D1', 'D2') and \
                        split_name(dm.get(n2, n2))[0] == split_name(dm.get(m, m))[0]:
                    calls = calls + rebuilt[n2][1]
                    strs = strs + rebuilt[n2][2]
        calls = [(n, und and n not in defined) for n, und in calls]   # other rebuilt objects
        r_app = {app_name_rebuilt(n) for n, und in calls} - {None}
        r_libc = {alias(n) for n, und in calls if und and not n.startswith('_Z') and n not in twc_names} - IGNORE_IMPORTS
        r_cxx = {n for n, und in calls if und and n.startswith('_Z')}
        if c['variant']:     # gcc >= 4.3 deleting/complete variants call each other
            r_app.discard(c['name'].split('::')[-1])
            o_app.discard(c['name'].split('::')[-1])
        r_tab = {x[2:] for x in strs if x.startswith('\0T')}
        r_str = {x for x in strs if len(x) > MINSTR and not x.startswith('\0T')}
        # IDA follows pointer tables only partly: table strings may satisfy the original,
        # they are never "extra"
        r_str |= {x for x in r_tab if x in o_str}
        # IDA names the string at the referenced address; with merged string tails the
        # original may point into the middle of a longer literal ("tlog.txt")
        o_str = {x for x in o_str if x in r_str or not any(y.endswith(x) for y in r_str)}
        notes = []
        for lbl, o_, r_ in (('libc', o_libc, r_libc), ('app', o_app, r_app), ('str', o_str, r_str)):
            if o_ != r_:
                if o_ - r_:
                    notes.append('%s missing %s' % (lbl, sorted(o_ - r_)))
                if r_ - o_:
                    notes.append('%s extra %s' % (lbl, sorted(r_ - o_)))
        info = ''
        if o_cxx != r_cxx:
            info = 'cxx -%d +%d' % (len(o_cxx - r_cxx), len(r_cxx - o_cxx))
        status = 'OK' if not notes else 'DIFF'
        if c['tag'] == 'stub':
            status = 'STUB'
        ok += status == 'OK'
        diff += status == 'DIFF'
        rows.append((a, c, status, '; '.join(notes), info))

    if args.tsv:
        with open(args.tsv, 'w') as out:
            out.write('addr\tname\tfile\tstatus\tnotes\tcxx_info\n')
            for a, c, st, notes, info in rows:
                out.write('0x%08x\t%s\t%s\t%s\t%s\t%s\n' % (a, c['name'] + ('[%s]' % c['variant'] if c['variant'] else ''),
                                                            c['file'], st, notes, info))
    counts = {}
    for r in rows:
        counts[r[2]] = counts.get(r[2], 0) + 1
    print('claimed functions compared: %d  %s' % (len(rows), ' '.join('%s=%d' % kv for kv in sorted(counts.items()))))
    for a, c, st, notes, info in rows:
        if st not in ('OK',):
            print('%s 0x%08x %s %s' % (st, a, c['name'], notes))
    return 0 if diff == 0 and missing == 0 else 1


if __name__ == '__main__':
    sys.exit(main())
