"""Merge the plugin-button census inputs into the tables of docs/PLUGIN_BUTTONS_EVIDENCE.md.

usage: python -B -I plugin_button_report.py <census_raw.tsv> <evp_scan_dir_or_json...>
  census_raw.tsv   output of plugin_button_census (scene sets SD / HD / XD)
  evp_scan_*.json  output of ida_plugin_registrations.py (push buttons each plugin binary registers)

Prints (1) every saved push button with scene and instance counts, (2) the buttons each plugin binary
registers that no scene saves (as far as the scanned binaries show), (3) registered buttons per plugin.
The reach columns (controller / plugin-to-plugin) are not computed here: they come from the controller
source and the plugin string scan listed in the evidence page.
"""
import collections
import glob
import json
import os
import re
import sys


def main(argv):
    raw = argv[0]
    saved_scenes = collections.defaultdict(set)
    saved_inst = collections.Counter()
    plugin_scenes = collections.defaultdict(set)
    sets = collections.defaultdict(set)
    for line in open(raw, encoding='utf-8-sig'):
        f = line.rstrip('\r\n').split('\t')
        if f[0] == 'PLUGIN':
            plugin_scenes[f[3]].add((f[1], f[2]))
        elif f[0] == 'BUTTON':
            key = (f[3], f[4])
            saved_scenes[key].add((f[1], f[2]))
            saved_inst[key] += 1
    registered = collections.defaultdict(set)
    files = []
    for arg in argv[1:]:
        files += glob.glob(os.path.join(arg, '*.json')) if os.path.isdir(arg) else [arg]
    for path in files:
        for evp, entry in json.load(open(path)).items():
            plugin = os.path.splitext(os.path.basename(evp))[0]
            for r in entry['registrations']:
                if r.get('api') != 'evRegisterPushButton':
                    continue
                m = re.match(r'\s*"([^"]*)"\s*,\s*"([^"]*)"\s*,\s*(\d+)', r['args'])
                if m:
                    registered[plugin].add((m.group(1), m.group(2).strip(), int(m.group(3))))
    print('| plugin | button | scenes (SD/HD/XD) | instances |')
    print('| --- | --- | --- | --- |')
    for key in sorted(saved_scenes, key=lambda k: (-len(saved_scenes[k]), k)):
        by = collections.Counter(s for s, _ in saved_scenes[key])
        print('| %s | %s | %d (%d/%d/%d) | %d |' % (key[0], key[1], len(saved_scenes[key]), by['SD'], by['HD'], by['XD'], saved_inst[key]))
    print()
    print('registered buttons per scanned plugin binary (all pools): %d plugins with at least one' % len(registered))
    unsaved = []
    for plugin, buttons in sorted(registered.items()):
        names = {b[0] for b in buttons}
        saved = {k[1] for k in saved_scenes if k[0] == plugin}
        if plugin in plugin_scenes or saved:
            missing = names - saved
            if missing:
                unsaved.append((plugin, sorted(missing)))
    for plugin, buttons in sorted(registered.items()):
        used = len(plugin_scenes.get(plugin, ()))
        print('%-28s scenes=%-4d %s' % (plugin, used, ', '.join('%s(%d)' % (b[0], b[2]) for b in sorted(buttons, key=lambda b: b[2]))))
    print()
    print('buttons registered by a plugin that scenes use, but saved by no scene:')
    for plugin, buttons in unsaved:
        print('  ', plugin, buttons)


if __name__ == '__main__':
    main(sys.argv[1:])
