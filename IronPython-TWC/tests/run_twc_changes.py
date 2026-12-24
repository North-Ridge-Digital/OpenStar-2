"""Run tests/twc_changes.py under several variant directories and compare the outputs.

usage: python -I run_twc_changes.py <out-dir> <name>=<variant-dir> ...
The first two variants must produce identical output (e.g. twc=... mine=...);
the output of every variant is written to <out-dir>/<name>.out and a diff of each
further variant against the first is printed.
"""
import difflib, os, shutil, subprocess, sys

here = os.path.dirname(os.path.abspath(__file__))
out_dir = os.path.abspath(sys.argv[1])
variants = [a.split('=', 1) for a in sys.argv[2:]]
outs = {}
for name, vdir in variants:
    scratch = os.path.join(out_dir, name + '.scratch')
    if os.path.exists(scratch):
        shutil.rmtree(scratch)
    os.makedirs(scratch)
    env = dict(os.environ, TEMP=scratch, TMP=scratch)
    p = subprocess.run([os.path.join(vdir, 'ipy.exe'), os.path.join(here, 'twc_changes.py'), scratch],
                       capture_output=True, env=env, cwd=scratch, timeout=600, stdin=subprocess.DEVNULL)
    text = (p.stdout + p.stderr).decode('utf-8', 'replace').replace('\r\n', '\n').lstrip('\ufeff')
    text = text.replace(scratch, '<scratch>')
    outs[name] = text
    open(os.path.join(out_dir, name + '.out'), 'w', encoding='utf-8').write(text)
    print('%s: exit %d, %d lines' % (name, p.returncode, len(text.splitlines())))

(n0, _), (n1, _) = variants[0], variants[1]
same = outs[n0] == outs[n1]
print('%s vs %s: %s' % (n0, n1, 'IDENTICAL' if same else 'DIFFERENT'))
for name, _ in variants[1:]:
    if outs[name] != outs[n0]:
        sys.stdout.writelines(difflib.unified_diff(outs[n0].splitlines(True), outs[name].splitlines(True), n0, name, n=0))
sys.exit(0 if same else 1)
