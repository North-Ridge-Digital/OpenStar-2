"""Find plugin binaries (.evp/.dll) that contain command text with INVOKE (plugin-to-plugin sends).

usage: python -B -I evp_invoke_scan.py <dir> [<dir> ...]
For every distinct file content (by SHA-1) prints the plugin names that contain the ASCII or UTF-16
string "INVOKE" together with each printable string that contains it.
"""
import hashlib
import os
import re
import sys

ASCII = re.compile(rb'[\x20-\x7e]{4,}')
WIDE = re.compile(rb'(?:[\x20-\x7e]\x00){4,}')


def strings_with(data, needle):
    out = []
    for m in ASCII.finditer(data):
        s = m.group().decode('ascii')
        if needle in s:
            out.append(('a', s))
    for m in WIDE.finditer(data):
        s = m.group().decode('utf-16le')
        if needle in s:
            out.append(('w', s))
    return out


def main(dirs):
    seen = {}
    for d in dirs:
        for root, _, files in os.walk(d):
            for f in sorted(files):
                if not f.lower().endswith(('.evp', '.dll')):
                    continue
                path = os.path.join(root, f)
                data = open(path, 'rb').read()
                key = hashlib.sha1(data).hexdigest()
                if key in seen:
                    seen[key][0].append(path)
                    continue
                seen[key] = ([path], strings_with(data, 'INVOKE'))
    for key, (paths, hits) in sorted(seen.items(), key=lambda kv: os.path.basename(kv[1][0][0]).lower()):
        if hits:
            print(os.path.basename(paths[0]), 'x%d' % len(paths))
            for kind, s in hits:
                print('   ', kind, repr(s))


if __name__ == '__main__':
    main(sys.argv[1:])
