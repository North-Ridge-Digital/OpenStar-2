# Exercises the areas TWC changed in IronPython 1.1.2.  Run with the ipy.exe of a
# variant directory (see make_variant.py):
#     ipy.exe tests\twc_changes.py <scratch-dir>
# Prints one line per observation; run_twc_changes.py diffs the output of TWC's
# original DLL against this repository's build (they must be identical) and against
# upstream 1.1.2 (differences are the TWC changes).
import sys, nt
import clr
clr.AddReference('IronPython')
from IronPython.Hosting import PythonEngine, EngineOptions
from IronPython.Compiler import Options
import System

scratch = sys.argv[1]
def p(name):
    return scratch + '\\' + name

def show(label, value):
    print '%-48s %s' % (label, value)

def attempt(label, f):
    try:
        show(label, f())
    except Exception, e:
        show(label, 'raised %s: %s' % (type(e).__name__, e))

# --- options --------------------------------------------------------------------
show('Options.GenerateModulesAsSnippets', Options.GenerateModulesAsSnippets)

# --- file descriptors in this (console) engine -----------------------------------
f = open(p('a.txt'), 'w')
show('first file fileno (console engine)', f.fileno())
show('sys.stdout.fileno()', sys.stdout.fileno())
f.write('hello')
f.close()

fd = nt.open(p('b.txt'), nt.O_CREAT | nt.O_RDWR | nt.O_TRUNC)
show('nt.open fd', fd)
nt.write(fd, 'abc\ndef\n')
attempt('nt.fstat(fd).st_size before close', lambda: nt.fstat(fd)[6])
nt.close(fd)
attempt('nt.close(fd) twice', lambda: nt.close(fd))
fd = nt.open(p('b.txt'), nt.O_RDONLY)
show('nt.open fd (reopen)', fd)
attempt('nt.read(fd, 3)', lambda: repr(nt.read(fd, 3)))
ff = nt.fdopen(fd)
show('nt.fdopen(fd) is file', isinstance(ff, file))
nt.close(fd)
attempt('nt.read on closed fd', lambda: nt.read(fd, 1))
attempt('nt.fdopen(12345)', lambda: nt.fdopen(12345))

# --- subclassing file (needs PythonFile's public constructors) --------------------
def subclass_file():
    class myfile(file): pass
    return 'ok'
attempt('class myfile(file)', subclass_file)

# --- two hosted engines -----------------------------------------------------------
setup = '''
import nt
f = open(path, 'w')
f.write(text)
fd = f.fileno()
'''
engines = []
for i in range(2):
    e = PythonEngine()
    e.Globals['path'] = p('engine%d.txt' % i)
    e.Globals['text'] = 'engine %d' % i
    e.Execute(setup)
    engines.append(e)
    show('engine%d: first file fileno' % i, e.Globals['fd'])
    show('engine%d: sys.stdout.fileno()' % i, e.Evaluate('__import__("sys").stdout.fileno()'))

e0, e1 = engines
f0 = e0.Globals['f']
fd0 = e0.Globals['fd']
show('engine0 fd == engine1 fd', fd0 == e1.Globals['fd'])
e1.Globals['other_fd'] = fd0
attempt('engine1: nt.fdopen(engine0 fd) is engine0 file',
        lambda: e1.Evaluate('nt.fdopen(other_fd)') is f0)
attempt('console: nt.fdopen(engine0 fd) is engine0 file', lambda: nt.fdopen(fd0) is f0)

# hosted std streams
ms = System.IO.MemoryStream()
e0.SetStandardOutput(ms)
e0.Execute('print "to hosted stdout"')
show('hosted stdout bytes', ms.Length)

show('engine0 file closed before Dispose', f0.closed)
e0.Dispose()
show('engine0 file closed after Dispose', f0.closed)
attempt('hosted stdout stream readable after Dispose', lambda: ms.CanRead)
f1 = e1.Globals['f']
show('engine1 file closed after engine0.Dispose', f1.closed)
e1.Dispose()
show('engine1 file closed after Dispose', f1.closed)
show('engine0.txt content', repr(open(p('engine0.txt')).read()))

# --- generated names: class / function compiled in a hosted engine ---------------
e2 = PythonEngine()
e2.Execute('''
class C(object):
    def m(self): return 42
def g(a, b=2): return a + b
''')
show('hosted class name', e2.Evaluate('C.__name__'))
show('hosted method result', e2.Evaluate('C().m()'))
show('hosted function name', e2.Evaluate('g.func_name'))
show('hosted function call', e2.Evaluate('g(1)'))

# --- import of a module (snippet vs per-module assembly) --------------------------
mod = open(p('twcmod.py'), 'w')
mod.write('def f(): return __name__\n')
mod.close()
sys.path.append(scratch)
import twcmod
show('imported module f()', twcmod.f())
before = set(nt.listdir(scratch))
show('files written next to module', sorted([x for x in before if x.startswith('twcmod') and x != 'twcmod.py']))
print 'done'
