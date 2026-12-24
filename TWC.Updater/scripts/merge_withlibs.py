"""merge_withlibs.py -- build TWC.UpdaterWithLibs.exe, the ILMerged form of TWC.Updater that the i2
unit starts from C:\\temp (I2Service copies it there and runs it before the other services).

The stock 7.4.5.1535 exe (282624 bytes, 2020-06-30) is TWC.Updater merged with TWC.SE.Util and
ICSharpCode.SharpZipLib 0.85.4.369; TWC.Util, TWC.SE.SNMP and System.Management.Automation stay
external references.  Assembly identity TWC.UpdaterWithLibs 7.4.5.1535, entry point
TWC.I2.Updater.Program.Main, corflags ILONLY|32BITREQUIRED, metadata version string v4.0.20926,
Win32 version resource = TWC.Updater's (OriginalFilename TWC.Updater.exe).

No ILMerge is installed here (and nothing is downloaded), so this does the same merge with the
.NET Framework round-trip tools: ildasm each input, join the IL, ilasm the result.
  * the primary (TWC.Updater) supplies the manifest (renamed), module directives and .res;
  * references [TWC.SE.Util] / [ICSharpCode.SharpZipLib] become local;
  * compiler-generated attribute types defined by more than one input are kept once;
  * secondary inputs' <PrivateImplementationDetails> and .data labels get a per-input suffix,
    as ILMerge does.

usage: python -I merge_withlibs.py <bin dir with TWC.Updater.exe, TWC.SE.Util.dll,
       ICSharpCode.SharpZipLib.dll> <work dir> <output exe>
"""
import os
import re
import shutil
import subprocess
import sys

ILDASM = r'C:\Program Files (x86)\Microsoft SDKs\Windows\v10.0A\bin\NETFX 4.8 Tools\ildasm.exe'
ILASM = r'C:\Windows\Microsoft.NET\Framework\v4.0.30319\ilasm.exe'
PRIMARY = 'TWC.Updater.exe'
SECONDARY = ['TWC.SE.Util.dll', 'ICSharpCode.SharpZipLib.dll']
MERGED_ASM = 'TWC.UpdaterWithLibs'
MDV = 'v4.0.20926'
# compiler-generated types that each Roslyn-built input defines; identical, keep the first
DEDUPE = {'Microsoft.CodeAnalysis.EmbeddedAttribute',
          'System.Runtime.CompilerServices.RefSafetyRulesAttribute',
          'System.Runtime.CompilerServices.NullableAttribute',
          'System.Runtime.CompilerServices.NullableContextAttribute',
          'System.Runtime.CompilerServices.IsReadOnlyAttribute'}


def items(text):
    """top-level items: each starts at a column-0 line beginning with '.'"""
    cur, out = [], []
    for line in text.splitlines(keepends=True):
        if line.startswith('.') and cur:
            out.append(''.join(cur))
            cur = []
        cur.append(line)
    if cur:
        out.append(''.join(cur))
    return out


def class_name(item):
    head = item.split('{', 1)[0]
    head = re.sub(r'\bextends\b.*|\bimplements\b.*', '', head, flags=re.S)
    toks = head.split()
    return toks[-1].strip("'") if toks else ''


def main(bindir, work, out):
    if os.path.exists(work):
        shutil.rmtree(work)
    os.makedirs(work)
    merged_names = [os.path.splitext(f)[0] for f in SECONDARY]
    externs, modexterns, typelist, body, header, manifest = {}, [], [], [], [], ''
    defined = set()
    for idx, f in enumerate([PRIMARY] + SECONDARY):
        name = os.path.splitext(f)[0]
        d = os.path.join(work, name)
        os.makedirs(d)
        subprocess.check_call([ILDASM, '/utf8', '/typelist', '/nobar', '/out=%s.il' % name,
                               os.path.join(bindir, f)], cwd=d, stdout=subprocess.DEVNULL)
        for extra in os.listdir(d):            # managed resources (.resources etc.)
            if not extra.endswith(('.il', '.res')):
                shutil.copy(os.path.join(d, extra), os.path.join(work, extra))
        text = open(os.path.join(d, name + '.il'), encoding='utf-8-sig').read()
        for m in merged_names:
            text = text.replace('[%s]' % m, '')
        if idx:
            tag = 'M%d' % idx
            text = text.replace("'<PrivateImplementationDetails>'", "'<PrivateImplementationDetails>%s'" % tag)
            text = re.sub(r'\b([ID]_[0-9A-F]{8})\b', r'\1_' + tag, text)
        for it in items(text):
            first = it.split(None, 2)
            kw = first[0]
            if kw == '.typelist':
                inner = it[it.find('{') + 1:it.rfind('}')]
                typelist += [t for t in inner.split() if t not in typelist]
            elif kw == '.module' and len(first) > 1 and first[1] == 'extern':
                if it.strip() not in modexterns:
                    modexterns.append(it.strip())
            elif kw == '.assembly' and len(first) > 1 and first[1] == 'extern':
                ename = it.split()[2]
                if ename not in merged_names and ename not in externs:
                    externs[ename] = it
            elif kw == '.assembly':
                if idx == 0:
                    manifest = re.sub(r'^\.assembly\s+\S+', '.assembly ' + MERGED_ASM, it, count=1)
            elif kw in ('.module', '.imagebase', '.file', '.stackreserve', '.subsystem', '.corflags'):
                if idx == 0:
                    if kw == '.module':
                        it = '.module %s.exe\n' % MERGED_ASM + it.split('\n', 1)[1]
                    header.append(it)
            elif kw == '.class':
                cn = class_name(it)
                if cn in DEDUPE and cn in defined:
                    continue
                defined.add(cn)
                body.append(it)
            else:
                body.append(it)
    il = []
    if typelist:
        il.append('.typelist\n{\n' + '\n'.join('  ' + t for t in typelist) + '\n}\n')
    il += [m + '\n' for m in modexterns]
    il += list(externs.values())
    il.append(manifest)
    il += header
    il += body
    src = os.path.join(work, MERGED_ASM + '.il')
    open(src, 'w', encoding='utf-8').write(''.join(il))
    res = os.path.join(work, os.path.splitext(PRIMARY)[0], os.path.splitext(PRIMARY)[0] + '.res')
    cmd = [ILASM, '/exe', '/quiet', '/nologo', '/mdv=' + MDV, '/output=' + os.path.abspath(out), src]
    if os.path.exists(res):
        cmd.insert(3, '/resource=' + res)
    subprocess.check_call(cmd, cwd=work)
    print('wrote', out)


if __name__ == '__main__':
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    main(*sys.argv[1:])
