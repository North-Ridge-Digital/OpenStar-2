#!/usr/bin/env python3
"""tsii_funcmap.py - classify every function of tsii.x against the reconstruction.

Inputs
  decomp_native/tsii/tsii_funcinfo.json   IDA function list (tools/ida_funcinfo.py)
  src/ppc/apps/tsii/*.{h,cpp}             address comments:  /* 0xADDR[, 0xADDR...] name ... */
                                          optional tags: [stub] [tmpl] [ext]
Classes
  impl   claimed by a reconstruction comment
  stub   claimed with [stub] (body not recovered)
  ext    TWC C library, mapped in twclib_map.h onto src/ppc/apps/davinci
  tmpl   header instantiation (boost/libstdc++) inside a C++ unit: either listed with
         [tmpl] or unclaimed and auto-classified; suspicious ones are flagged
  crt    compiler/libc start-up code
Output: TSV (one row per function) + summary/problems on stdout. Exit 1 on problems
(claimed address that is not a function start, address claimed twice, suspicious
unclaimed function).

usage: python tools/tsii_funcmap.py [--tsv docs/verify/tsii_funcmap.tsv]
"""
import argparse
import glob
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'src', 'ppc', 'apps', 'tsii')

# Translation units in address order (start addresses; each unit ends where the next
# begins). Unreferenced root functions in front of a unit's __verify_grouping belong to it.
UNITS = [
    (0x100070f4, 'crt1/crti (start, __do_global_dtors_aux, frame_dummy)', 'crt'),
    (0x10007214, 'main.cpp', 'cpp'),
    (0x1000c130, 'FrameBuffer.cpp', 'cpp'),
    (0x1000c320, 'MsgDispatcher.cpp', 'cpp'),
    (0x1000f9bc, 'Msg.cpp', 'cpp'),
    (0x10010254, 'MsgChannel.cpp', 'cpp'),
    (0x10019058, 'OfflineDecoderMgr.cpp', 'cpp'),
    (0x1001e2b4, 'OnlineDecoderMgr.cpp', 'cpp'),
    (0x10022160, 'PipelineMgr.cpp', 'cpp'),
    (0x10028124, 'TestCbObject.cpp', 'cpp'),
    (0x1002926c, 'FrameFree.cpp', 'cpp'),
    (0x10029758, 'BrdConfigMgr.cpp', 'cpp'),
    (0x1002dfe4, 'NielsenMgr.cpp', 'cpp'),
    (0x10032388, 'TWC C library (twclib_map.h)', 'ext'),
    (0x1003f824, 'NielsenCommander.cpp', 'opt'),
    (0x10040604, 'FpgaAccess.cpp', 'opt'),
    (0x10040840, 'libc_nonshared/crtn (__libc_csu_*, save/rest helpers, __do_global_ctors_aux)', 'crt'),
    (0x10040b54, None, None),
]

TEXT_LO, TEXT_HI = 0x100070f4, 0x10040b54
COMMENT = re.compile(r'/\*\s*(0x[0-9a-fA-F]{8}(?:\s*,\s*0x[0-9a-fA-F]{8})*)\s*(.*?)(?:\*/|$)')
TAG = re.compile(r'\[(stub|tmpl|ext|crt)\]')

# PLT imports an instantiated boost/libstdc++ template has no business calling directly
APP_IMPORTS = {'open', 'close', 'read', 'write', 'ioctl', 'mmap', 'mmap64', 'munmap', 'printf',
               'puts', 'fopen', 'fclose', 'fprintf', 'fgets', 'fputs', 'getenv', 'system',
               'usleep', 'sleep', 'socket', 'bind', 'recvfrom', 'sendto', 'select', 'tcsetattr',
               'tcgetattr', 'cfmakeraw', 'sscanf', 'sprintf', 'snprintf',
               'sched_setscheduler', 'rename', 'unlink', 'stat'}
LIB_STRING = re.compile(r'boost|\.hpp|basic_string|vector|deque|list|map|_M_|__n|locale|'
                        r'thread|mutex|condition|date|time|gregorian|posix|year|month|day|'
                        r'%|^\s*$|px != 0|bad|out of range|invalid|failed|[Ee]rror|lock|sp_', re.I)


def unit_of(addr):
    for (lo, name, kind), (hi, _, _) in zip(UNITS, UNITS[1:]):
        if lo <= addr < hi:
            return name, kind
    return None, None


NAMED = re.compile(r'(?:[\w:<>]+[\s*&]+)?[A-Za-z_~][\w:~]*\(')
DEFN = re.compile(r'^\s*(?:(?:static|inline|virtual|explicit|const|unsigned|signed|struct)\s+)*'
                  r'(?:[\w:<>]+[\s*&]+)?([A-Za-z_~][\w:~]*)\s*\(([^;{]*)')


def definition_after(lines, ln, trailing):
    """name(params) of the function defined/declared right after a comment (same line
    for a trailing declaration comment), or None."""
    m = DEFN.match(lines[ln].split('/*')[0])
    if m and m.group(1) not in ('if', 'while', 'for', 'switch', 'return'):
        return '%s(%s' % (m.group(1), m.group(2).strip())
    if trailing:
        return None
    i = ln + 1
    while i < len(lines) and (lines[i].strip().startswith('*') or lines[i].strip().startswith('//')
                              or lines[i].strip().startswith('template') or not lines[i].strip()):
        i += 1
        if i - ln > 12:
            return None
    if i < len(lines):
        m = DEFN.match(lines[i])
        if m and m.group(1) not in ('if', 'while', 'for', 'switch', 'return', 'class', 'struct'):
            return '%s(%s' % (m.group(1), m.group(2).strip())
    return None


def _stem(rel):
    return os.path.splitext(os.path.basename(rel))[0]


def load_claims():
    """addr -> (tag, text, file). An address may be mentioned in several files (header
    declaration, definition, a caller's note); the claim in the file of the address's own
    unit (same stem as the unit's .cpp) wins, a named mention fills in a bare one. Two
    different files of the owning unit giving different names is a problem; mentions
    outside the owning unit are references."""
    cands = {}
    for path in sorted(glob.glob(os.path.join(SRC, '*.h')) + glob.glob(os.path.join(SRC, '*.cpp'))):
        rel = os.path.relpath(path, ROOT).replace('\\', '/')
        lines = open(path, encoding='utf-8', errors='replace').read().split('\n')
        for ln, line in enumerate(lines):
            for m in COMMENT.finditer(line):
                pre = line[:m.start()]
                if pre.strip() not in ('',) and not pre.strip().endswith(';') and not pre.strip().endswith('}'):
                    continue
                text = m.group(2).strip()
                t = TAG.search(text)
                tag = t.group(1) if t else 'impl'
                if not NAMED.match(text):
                    defn = definition_after(lines, ln, bool(pre.strip()))
                    if defn:
                        text = defn + ' -- ' + text
                for a in re.findall(r'0x[0-9a-fA-F]{8}', m.group(1)):
                    a = int(a, 16)
                    if not TEXT_LO <= a < TEXT_HI:
                        continue    # data addresses (statics) and constants
                    cands.setdefault(a, []).append((tag, text, rel))
            lm = re.match(r'\s*\*\s*(0x[0-9a-fA-F]{8})\s+\[(stub|tmpl|ext|crt)\]\s*(.*)', line)
            if lm:
                cands.setdefault(int(lm.group(1), 16), []).append((lm.group(2), lm.group(3).strip(), rel))
    claims, problems = {}, []
    for a, lst in cands.items():
        unit, kind = unit_of(a)
        ustem = os.path.splitext(unit)[0] if unit else None
        own = [c for c in lst if _stem(c[2]) == ustem] or \
              ([c for c in lst if c[0] == 'ext'] if kind == 'ext' else [])
        if not own:
            # inline header members emitted out of line where they are used
            files = sorted({c[2] for c in lst})
            if len(files) > 1 and not all(f.endswith('.h') for f in files):
                problems.append('0x%08x mentioned in %s, none of them its unit %s' % (a, files, unit))
            own = lst
        named = [c for c in own if c[1] and c[1][0] not in ':-(']
        best = [c for c in named if c[2].endswith('.cpp')] or named or own
        names = set()
        for c in named:
            nm = re.match(r'(?:[\w:<>]+[\s*&]+)?([A-Za-z_~][\w:~]*)\(', c[1])
            if nm:
                names.add(nm.group(1).split('::')[-1])
        if len(names) > 1:
            problems.append('0x%08x named differently in its unit: %s' % (a, sorted(names)))
        claims[a] = best[0]
    return claims, problems


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--funcinfo', default=os.path.join(ROOT, 'decomp_native', 'tsii', 'tsii_funcinfo.json'))
    ap.add_argument('--tsv')
    args = ap.parse_args()

    funcs = [f for f in json.load(open(args.funcinfo))['functions'] if f['seg'] == '.text']
    starts = {f['start']: f for f in funcs}
    claims, problems = load_claims()
    for a in sorted(claims):
        if a not in starts and claims[a][0] != 'ext':
            problems.append('0x%08x (%s) is not an IDA function start' % (a, claims[a][2]))
        elif a not in starts:
            problems.append('0x%08x [ext] is not an IDA function start' % a)

    rows, counts = [], {}
    suspicious = []
    for f in sorted(funcs, key=lambda f: f['start']):
        a = f['start']
        unit, kind = unit_of(a)
        if a in claims:
            tag, text, rel = claims[a]
            cls, name = tag, text
        elif kind == 'crt':
            cls, name, rel = 'crt', f['name'], ''
        elif kind == 'ext':
            cls, name, rel = 'missing', f['name'], ''
            problems.append('0x%08x in the TWC library but not in twclib_map.h' % a)
        elif kind == 'opt':
            cls, name, rel = 'missing', f['name'], ''
            problems.append('0x%08x in optimised unit %s is unclaimed' % (a, unit))
        else:
            cls, rel = 'tmpl', ''
            name = f['name'] if '+' not in f['name'] and not f['name'].startswith('sub_') else ''
            imports = {c[1].lstrip('.') for c in f['calls'] if c[1].startswith('.')}
            app = sorted(imports & APP_IMPORTS)
            strs = [s[2] for s in f['strings'] if not LIB_STRING.search(s[2])]
            if app or strs:
                suspicious.append('0x%08x %s unclaimed, calls %s strings %s' % (a, unit, app, strs))
        counts[cls] = counts.get(cls, 0) + 1
        rows.append((a, f['end'], unit or '?', cls, name, rel))

    if args.tsv:
        with open(args.tsv, 'w', newline='\n') as o:
            o.write('addr\tsize\tunit\tclass\tname\tfile\n')
            for a, e, unit, cls, name, rel in rows:
                o.write('0x%08x\t%d\t%s\t%s\t%s\t%s\n' % (a, e - a, unit, cls, name, rel))

    print('functions: %d' % len(rows))
    for k in sorted(counts):
        print('  %-8s %d' % (k, counts[k]))
    per_unit = {}
    for a, e, unit, cls, name, rel in rows:
        per_unit.setdefault(unit, {}).setdefault(cls, 0)
        per_unit[unit][cls] += 1
    print('per unit:')
    for lo, unit, kind in UNITS[:-1]:
        print('  %-40s %s' % (unit[:40], ' '.join('%s=%d' % kv for kv in sorted(per_unit.get(unit, {}).items()))))
    for p in problems:
        print('PROBLEM ' + p)
    for s in suspicious:
        print('SUSPICIOUS ' + s)
    return 1 if problems or suspicious else 0


if __name__ == '__main__':
    sys.exit(main())
