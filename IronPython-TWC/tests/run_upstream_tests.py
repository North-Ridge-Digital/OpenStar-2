r"""Run upstream's Src/Tests/test_*.py, each in a fresh ipy.exe, against one IronPython build.

usage: python -I run_upstream_tests.py <variant-dir> <result.json> [test ...]

<variant-dir> must look like the upstream layout the tests expect (sys.prefix):
    as created by make_variant.py (ipy.exe, the DLLs under test, Src\Tests, Lib)
TEMP/TMP are pointed at <variant-dir>\tmp so nothing is written to C:.
A test passes when ipy.exe exits with 0 within the timeout.
"""
import json, os, subprocess, sys, time

vdir, result = os.path.abspath(sys.argv[1]), sys.argv[2]
tests_dir = os.path.join(vdir, 'Src', 'Tests')
names = sys.argv[3:] or sorted(f[:-3] for f in os.listdir(tests_dir) if f.startswith('test_') and f.endswith('.py'))
tmp = os.path.join(vdir, 'tmp')
os.makedirs(tmp, exist_ok=True)
env = dict(os.environ, TEMP=tmp, TMP=tmp)
res = {}
for n in names:
    t0 = time.time()
    try:
        p = subprocess.run([os.path.join(vdir, 'ipy.exe'), os.path.join(tests_dir, n + '.py')], cwd=vdir, env=env,
                           capture_output=True, timeout=600, stdin=subprocess.DEVNULL)
        rc = p.returncode
        out = (p.stdout + p.stderr).decode('utf-8', 'replace')
    except subprocess.TimeoutExpired as e:
        rc = 'timeout'
        out = ((e.stdout or b'') + (e.stderr or b'')).decode('utf-8', 'replace')
    res[n] = {'rc': rc, 'secs': round(time.time() - t0, 1), 'tail': out.strip().splitlines()[-15:]}
    print(n, rc, res[n]['secs'], flush=True)
json.dump(res, open(result, 'w'), indent=1)
print('passed %d / %d' % (sum(1 for r in res.values() if r['rc'] == 0), len(res)))
