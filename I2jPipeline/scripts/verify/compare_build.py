#!/usr/bin/env python3
"""Function-by-function comparison of a rebuilt I2JPipeline.exe with the original.

usage: python -I compare_build.py --orig <orig.exe> --orig-dis <orig.dis>
                                  --new <new.exe> --new-dis <new.dis>
                                  --dwarf-json <.ida/<b>/dwarf_types.json>
                                  --label hd --out <report.md> [--tsv <detail.tsv>]

<x>.dis = `i686-w64-mingw32-objdump -d --no-show-raw-insn <x>.exe` (scripts/verify/run_verify.sh).

Universe: every DWARF subprogram of the original that has code (DW_AT_low_pc),
i.e. the functions compiled from this project's sources.  CRT/libgcc/import
thunks are not compared.  For each function:

  present   out-of-line in both / only in the original / only in the rebuild
  callees   names of direct call/tail-jump targets and IAT (import) calls,
            normalised (leading '_' and '@N' stripped, GCC clone suffixes
            .isra/.constprop/.part/.cold removed)
  strings   NUL-terminated string literals referenced through absolute
            operands (i386 code addresses its .rdata literals directly)

Two callee comparisons are reported: "exact" and "closure".  The closure
expands calls to project functions that are out-of-line in only one of the
two builds (one compiler inlined them, the other did not) into those
functions' own callees, and drops self-calls, so that differing inlining
decisions between GCC 4.7.0 and GCC 14 are not counted as differences.

A third, "normalised", comparison additionally
  - expands, per function, every project callee that one build calls and the
    other does not (the other build inlined it there) into that callee's own
    callees/strings, repeatedly (bounded depth);
  - ignores calls to memcpy/memset/memmove/memcmp/strlen/strcmp/strncmp,
    _byteswap_*, abort and the libgcc 64-bit division helpers, which GCC
    expands inline or not depending on version;
  - treats msvcrt's POSIX aliases as one name (_dup/dup, _read/read, ...);
  - reduces source-path strings (__FILE__, G_STRLOC) to the file's base name
    without the line number, since the rebuild's paths and line numbers are
    its own.
"""
import argparse
import collections
import json
import re
import struct
import sys

try:
    import pefile
except ImportError:
    sys.exit("pefile is required")

LBL = re.compile(r'^([0-9a-f]+) <(.+)>:$')
INS = re.compile(r'^\s+([0-9a-f]+):\s+(\S+)\s*(.*)$')
SUFFIX = re.compile(r'(\.(isra|constprop|part|cold|lto_priv)(\.\d+)?)+$')


BUILTIN = {'memcpy', 'memset', 'memmove', 'memcmp', 'strlen', 'strcmp', 'strncmp', 'abort',
           '_byteswap_ushort', '_byteswap_ulong', '_byteswap_uint64',
           '__umoddi3', '__udivmoddi4', '__moddi3', '__divmoddi4', '__divdi3', '__udivdi3'}
PATH = re.compile(r'^(?:[./A-Za-z0-9_-]*/)?([A-Za-z0-9_]+\.[ch])(?::\d+)?$')


def ncallee(c):
    if c in BUILTIN:
        return None
    return c.lstrip('_')


def nstr(x):
    m = PATH.match(x)
    return m.group(1) if m else x


def norm(name):
    if name.startswith('__imp__'):
        name = name[6:]
    if name.startswith('_'):
        name = name[1:]
    name = re.sub(r'@\d+$', '', name)
    name = SUFFIX.sub('', name)
    return name


class Exe:
    def __init__(self, path, dis):
        self.pe = pefile.PE(path)
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.secs = [(s.Name.rstrip(b'\0').decode(errors='replace'), self.base + s.VirtualAddress,
                      max(s.Misc_VirtualSize, s.SizeOfRawData), s) for s in self.pe.sections]
        self.iat = {}
        for e in getattr(self.pe, 'DIRECTORY_ENTRY_IMPORT', []):
            for imp in e.imports:
                nm = imp.name.decode() if imp.name else 'ord%d' % imp.ordinal
                self.iat[imp.address] = nm
        self.funcs = {}      # norm name -> list of (start, label)
        self.calls = collections.defaultdict(set)
        self.strs = collections.defaultdict(set)
        self._strcache = {}
        self._parse(dis)

    def is_code_or_data(self, va):
        for name, start, size, sec in self.secs:
            if name in ('.text', '.data', '.rdata', '.bss') and start <= va < start + size:
                return True
        return False

    def string_at(self, va):
        if va in self._strcache:
            return self._strcache[va]
        s = None
        for name, start, size, sec in self.secs:
            if name in ('.rdata', '.data') and start <= va < start + size:
                off = va - start
                data = sec.get_data()
                end = data.find(b'\0', off)
                # a literal starts after a NUL (or at the section start);
                # addresses into the middle of data (jump tables) do not
                if end > off + 1 and (off == 0 or data[off - 1] == 0):
                    raw = data[off:end]
                    # a pointer stored in data (vtable/jump table) is not a literal
                    word = struct.unpack('<I', data[off:off + 4])[0] if off + 4 <= len(data) else 0
                    if self.is_code_or_data(word):
                        pass
                    elif all(32 <= c < 127 or c in (9, 10, 13) for c in raw):
                        s = raw.decode()
                break
        self._strcache[va] = s
        return s

    def _parse(self, dis):
        cur = None
        labels = {}
        lines = open(dis, encoding='utf-8', errors='replace').read().splitlines()
        for ln in lines:
            m = LBL.match(ln)
            if m:
                labels[int(m.group(1), 16)] = m.group(2)
        self.labels = labels
        regimp = {}
        for ln in lines:
            m = LBL.match(ln)
            if m:
                regimp = {}
                cur = norm(m.group(2))
                self.funcs.setdefault(cur, []).append(int(m.group(1), 16))
                continue
            m = INS.match(ln)
            if not m or cur is None:
                continue
            op, rest = m.group(2), m.group(3)
            # GCC 14 loads an import's IAT slot into a register when it calls
            # the import more than once: mov 0x<iat>,%reg ... call *%reg
            t = re.match(r'0x([0-9a-f]+),%(e[a-z]{2})$', rest) if op == 'mov' else None
            if t and int(t.group(1), 16) in self.iat:
                regimp[t.group(2)] = norm(self.iat[int(t.group(1), 16)])
            elif op == 'mov':
                t = re.search(r',%(e[a-z]{2})$', rest)
                if t:
                    regimp.pop(t.group(1), None)
            t = re.match(r'\*%(e[a-z]{2})$', rest)
            if op.startswith('call') and t and t.group(1) in regimp:
                self.calls[cur].add(regimp[t.group(1)])
                continue
            if op.startswith('call') or op.startswith('jmp'):
                t = re.match(r'([0-9a-f]+) <([^>+]+)>', rest)
                if t:
                    tgt = norm(t.group(2))
                    if op.startswith('call') or int(t.group(1), 16) in labels:
                        if tgt != cur:
                            self.calls[cur].add(tgt)
                    continue
                t = re.match(r'\*0x([0-9a-f]+)$', rest)
                if t and int(t.group(1), 16) in self.iat:
                    self.calls[cur].add(norm(self.iat[int(t.group(1), 16)]))
                    continue
            for v in re.findall(r'\$?0x([0-9a-f]{6,8})\b', rest):
                s = self.string_at(int(v, 16))
                if s is not None:
                    self.strs[cur].add(s)


def resolve_thunks(exe):
    """Import thunks (jmp *IAT) appear as functions named after the import;
    calls to them are already recorded under that name.  Nothing to do,
    but drop the thunks themselves from the function table."""
    return exe


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--orig', required=True)
    ap.add_argument('--orig-dis', required=True)
    ap.add_argument('--new', required=True)
    ap.add_argument('--new-dis', required=True)
    ap.add_argument('--dwarf-json', required=True)
    ap.add_argument('--label', required=True)
    ap.add_argument('--out', required=True)
    ap.add_argument('--tsv')
    a = ap.parse_args()

    dj = json.load(open(a.dwarf_json))
    universe = {}
    for s in dj['subprograms']:
        if s.get('low_pc') and s.get('name'):
            universe.setdefault(s['name'], s.get('cu'))
    o = Exe(a.orig, a.orig_dis)
    n = Exe(a.new, a.new_dis)

    proj = set(universe)
    only_o = sorted(f for f in proj if f in o.funcs and f not in n.funcs)
    only_n = sorted(f for f in proj if f not in o.funcs and f in n.funcs)
    both = sorted(f for f in proj if f in o.funcs and f in n.funcs)
    missing = sorted(f for f in proj if f not in o.funcs)
    asym = set(only_o) | set(only_n)

    def closure(exe, f, seen=None):
        seen = seen or set()
        out = set()
        for c in exe.calls.get(f, ()):
            if c in asym and c not in seen:
                seen.add(c)
                out |= closure(o if c in o.funcs else n, c, seen)
            elif c not in asym:
                out.add(c)
        out.discard(f)
        return out

    def str_closure(exe, f, seen=None):
        seen = seen or set()
        out = set(exe.strs.get(f, ()))
        for c in exe.calls.get(f, ()):
            if c in asym and c not in seen:
                seen.add(c)
                out |= str_closure(o if c in o.funcs else n, c, seen)
        return out

    def nclosure(f):
        """normalised callee/string sets for f in both builds (see header)"""
        so, sn = set(o.calls.get(f, ())), set(n.calls.get(f, ()))
        to, tn = set(o.strs.get(f, ())), set(n.strs.get(f, ()))
        done = {f}
        for _ in range(4):
            extra_o = [c for c in so - sn if c in proj and c not in done and c in o.funcs]
            extra_n = [c for c in sn - so if c in proj and c not in done and c in n.funcs]
            if not extra_o and not extra_n:
                break
            for c in extra_o:
                done.add(c); so.discard(c); so |= o.calls.get(c, set()); to |= o.strs.get(c, set())
            for c in extra_n:
                done.add(c); sn.discard(c); sn |= n.calls.get(c, set()); tn |= n.strs.get(c, set())
        so -= done; sn -= done
        so = {y for y in map(ncallee, so) if y}
        sn = {y for y in map(ncallee, sn) if y}
        return so, sn, {nstr(x) for x in to}, {nstr(x) for x in tn}

    rows = []
    stats = collections.Counter()
    for f in both:
        co, cn = o.calls.get(f, set()), n.calls.get(f, set())
        so, sn = o.strs.get(f, set()), n.strs.get(f, set())
        ex_c = co == cn
        cl_o, cl_n = closure(o, f), closure(n, f)
        cl_c = cl_o == cl_n
        ex_s = so == sn
        sl_o, sl_n = str_closure(o, f), str_closure(n, f)
        cl_s = sl_o == sl_n
        no_c, nn_c, no_s, nn_s = nclosure(f)
        stats['callees_norm'] += no_c == nn_c
        stats['strings_norm'] += no_s == nn_s
        stats['both_norm'] += (no_c == nn_c and no_s == nn_s)
        stats['callees_exact'] += ex_c
        stats['callees_closure'] += cl_c
        stats['strings_exact'] += ex_s
        stats['strings_closure'] += cl_s
        rows.append((f, universe[f], ex_c, cl_c, ex_s, cl_s,
                     sorted(no_c - nn_c), sorted(nn_c - no_c), sorted(no_s - nn_s), sorted(nn_s - no_s),
                     no_c == nn_c, no_s == nn_s))

    w = open(a.out, 'w', encoding='utf-8', newline='\n')
    w.write('## Function comparison: %s\n\n' % a.label)
    w.write('Generated by `scripts/verify/compare_build.py`; do not edit.\n\n')
    w.write('| | count |\n|---|---|\n')
    w.write('| DWARF functions with code in the original | %d |\n' % len([f for f in proj if f in o.funcs]))
    w.write('| out-of-line in both builds | %d |\n' % len(both))
    w.write('| only in the original (inlined by GCC 14) | %d |\n' % len(only_o))
    w.write('| only in the rebuild (inlined by GCC 4.7.0) | %d |\n' % len(only_n))
    w.write('| callees identical (exact) | %d / %d |\n' % (stats['callees_exact'], len(both)))
    w.write('| callees identical (inlining closure) | %d / %d |\n' % (stats['callees_closure'], len(both)))
    w.write('| string literals identical (exact) | %d / %d |\n' % (stats['strings_exact'], len(both)))
    w.write('| string literals identical (inlining closure) | %d / %d |\n' % (stats['strings_closure'], len(both)))
    w.write('| callees identical (normalised) | %d / %d |\n' % (stats['callees_norm'], len(both)))
    w.write('| string literals identical (normalised) | %d / %d |\n' % (stats['strings_norm'], len(both)))
    w.write('| callees and strings identical (normalised) | %d / %d |\n\n' % (stats['both_norm'], len(both)))
    if only_o:
        w.write('Only in the original: ' + ', '.join('`%s`' % f for f in only_o) + '\n\n')
    if only_n:
        w.write('Only in the rebuild: ' + ', '.join('`%s`' % f for f in only_n) + '\n\n')
    diffs = [r for r in rows if not (r[10] and r[11])]
    w.write('### Functions that differ after normalisation (%d)\n\n' % len(diffs))
    if diffs:
        w.write('| function | CU | callees only orig | callees only rebuild | strings only orig | strings only rebuild |\n')
        w.write('|---|---|---|---|---|---|\n')
        for r in diffs:
            def fmt(xs):
                return '<br>'.join('`%s`' % x.replace('|', '\\|').replace('\n', '\\n')[:80] for x in xs) or ''
            w.write('| `%s` | %s | %s | %s | %s | %s |\n' % (r[0], (r[1] or '').split('/')[-1],
                                                           fmt(r[6]), fmt(r[7]), fmt(r[8]), fmt(r[9])))
    w.close()
    if a.tsv:
        with open(a.tsv, 'w', encoding='utf-8', newline='\n') as t:
            t.write('function\tcu\tcallees_exact\tcallees_closure\tstrings_exact\tstrings_closure\tcallees_norm\tstrings_norm\n')
            for r in rows:
                t.write('%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\n' % (r[:6] + r[10:12]))
    print('%s: both %d, only-orig %d, only-new %d, callees %d/%d (closure) %d (norm), strings %d/%d (closure) %d (norm), both-norm %d' % (
        a.label, len(both), len(only_o), len(only_n), stats['callees_closure'], len(both), stats['callees_norm'],
        stats['strings_closure'], len(both), stats['strings_norm'], stats['both_norm']))


if __name__ == '__main__':
    main()
