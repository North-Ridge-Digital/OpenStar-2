"""Summarise ab_scenes.ps1 output: which scenes are deterministic (base1 == base2) and whether new matches base there.

usage: python ab_scenes_summary.py <ab_scenes.txt>
"""
import re
import sys

deterministic = noisy = 0
changed = []
for line in open(sys.argv[1], encoding='utf-8-sig'):
    runs = re.findall(r'(base1|new1|base2|new2) drawn=(\S+) (\S+)', line)
    if len(runs) != 4:
        continue
    scene = line.split(' ')[0]
    base1, new1, base2, new2 = runs
    if base1[1:] == base2[1:]:
        deterministic += 1
        if new1[1:] != base1[1:] or new2[1:] != base1[1:]:
            changed.append(scene)
    else:
        noisy += 1
print('scenes %d: deterministic base (base1 == base2) %d, noisy base %d' % (deterministic + noisy, deterministic, noisy))
print('deterministic scenes where new differs from base: %d' % len(changed))
for scene in changed:
    print('   ', scene)
