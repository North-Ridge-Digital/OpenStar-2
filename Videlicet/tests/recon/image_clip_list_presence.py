"""For each imageClip list (.vln), report which listed frames exist on the mounted unit.

  python tests/recon/image_clip_list_presence.py <list-dir-or-file> [...] --alias "C:\\Program Files\\TWC\\i2\\Data\\ImageCuts=<unit root>\\Program Files (x86)\\TWC\\i2\\Data\\ImageCuts" [...]

Read-only: it only parses the list text and stats the mapped frame paths. A "missing middle" entry (a missing frame followed by an
existing one) is what changes which frame the thread-mode loader shows for a given animPos (docs/IMAGE_CLIP_MODES_EVIDENCE.md):
the engine loads by key, so the key of a missing entry fails, while a compacting loader would shift the later frames down.
"""
import argparse, os, re, sys

def alias_map(path, aliases):
    low = path.replace('/', '\\').lower()
    for src, dst in aliases:
        s = src.replace('/', '\\').lower().rstrip('\\')
        if low == s or low.startswith(s + '\\'):
            return dst.rstrip('\\') + path.replace('/', '\\')[len(s):]
    return path

def parse(text):
    base, entries, body = '', [], False
    for line in text.splitlines():
        if line.startswith('#'): continue
        line = line.lstrip(' \t')
        if not line: continue
        if not body:
            if line.startswith('BASE_PATH'):
                m = re.search(r"['\"](.*?)['\"]", line)
                base = m.group(1) if m else ''
            if line.strip() == '{': body = True
            continue
        if line.startswith('}'): break
        m = re.search(r"['\"](.*?)['\"]", line)
        if m: entries.append(m.group(1))
    return base, entries

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('paths', nargs='+')
    ap.add_argument('--alias', action='append', default=[])
    args = ap.parse_args()
    aliases = [tuple(a.split('=', 1)) for a in args.alias]
    files = []
    for p in args.paths:
        if os.path.isdir(p):
            files += [os.path.join(p, n) for n in sorted(os.listdir(p)) if n.lower().endswith('.vln')]
        else:
            files.append(p)
    totals = dict(lists=0, all_present=0, none_present=0, partial=0, missing_middle=0, entries=0, present=0)
    for f in files:
        text = open(f, encoding='utf-8', errors='replace').read()
        base, entries = parse(text)
        mapped = alias_map(base, aliases)
        flags = [os.path.exists(mapped + '\\' + e) for e in entries]
        totals['lists'] += 1; totals['entries'] += len(flags); totals['present'] += sum(flags)
        middle = any((not flags[i]) and any(flags[i + 1:]) for i in range(len(flags)))
        if flags and all(flags): totals['all_present'] += 1
        elif flags and not any(flags): totals['none_present'] += 1
        else: totals['partial'] += 1
        if middle: totals['missing_middle'] += 1
        status = 'all' if flags and all(flags) else 'none' if not any(flags) else 'partial'
        print('%-60s entries %3d present %3d %s%s' % (os.path.basename(f), len(flags), sum(flags), status, '  MISSING-MIDDLE' if middle else ''))
    print(totals)

if __name__ == '__main__':
    main()
