"""Lay out a directory in which upstream's tests run against a given IronPython.dll.

usage: python -I make_variant.py <repo> <variant-dir> <IronPython.dll> <IronMath.dll>

Creates <variant-dir> with ipy.exe (from the repo build), the given DLLs, a copy of
Src\\Tests, Src\\Scripts and Src\\IronPythonTest\\bin\\Debug\\IronPythonTest.dll, and Lib.

Harness patch (applied to the copy only): Src\\Tests\\lib\\type_util.py defines
`class myfile(file): pass` at import time.  With TWC's PythonFile (no public
constructors, see README) that class statement raises SystemError ("Parent does not
have a default constructor"), which would make every test that imports
lib.assert_util fail before running.  The copy wraps that one line in try/except so
the remaining tests run; test_file / tests that use type_util.myfile still see the
missing class.
"""
import os, shutil, sys

repo, vdir, ipdll, imdll = sys.argv[1:5]
if os.path.exists(vdir):
    shutil.rmtree(vdir)
os.makedirs(vdir)
shutil.copy2(os.path.join(repo, 'ipy.exe'), vdir)
shutil.copy2(ipdll, os.path.join(vdir, 'IronPython.dll'))
shutil.copy2(imdll, os.path.join(vdir, 'IronMath.dll'))
shutil.copytree(os.path.join(repo, 'Lib'), os.path.join(vdir, 'Lib'))
shutil.copytree(os.path.join(repo, 'Src', 'Tests'), os.path.join(vdir, 'Src', 'Tests'))
shutil.copytree(os.path.join(repo, 'Src', 'Scripts'), os.path.join(vdir, 'Src', 'Scripts'))
tdir = os.path.join(vdir, 'Src', 'IronPythonTest', 'bin', 'Debug')
os.makedirs(tdir)
shutil.copy2(os.path.join(repo, 'Src', 'IronPythonTest', 'bin', 'Debug', 'IronPythonTest.dll'), tdir)
shutil.copytree(os.path.join(repo, 'Src', 'IronPythonTest'), os.path.join(vdir, 'Src', 'IronPythonTest'),
                dirs_exist_ok=True, ignore=shutil.ignore_patterns('bin', 'obj'))

tu = os.path.join(vdir, 'Src', 'Tests', 'lib', 'type_util.py')
src = open(tu, newline='').read()
old = 'class myfile(file): pass'
assert src.count(old) == 1
src = src.replace(old, 'try:\r\n    class myfile(file): pass\r\nexcept SystemError: pass   # harness patch, see tests/make_variant.py')
open(tu, 'w', newline='').write(src)
print('variant ready:', vdir)
