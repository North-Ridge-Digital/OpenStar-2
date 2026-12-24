import os
import re
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import i2jpaths  # noqa: E402

txt = open(os.path.join(i2jpaths.raw_dir(), 'gstdbyenc.c'), encoding='utf-8',
           errors='replace').read()
flat = ' '.join(txt.split())
for m in re.finditer(r'g_param_spec_(\w+)\( (.{0,150}?)\);', flat):
    args = m.group(2)
    strs = re.findall(r'"([^"]*)"', args)
    rest = re.sub(r'"[^"]*"', '', args)
    rest = re.sub(r'\(int\)|\(unsigned int\)', '', rest)
    rest = ' '.join(rest.split())
    print('%-8s %-22s %-30s %s' % (m.group(1), (strs + [''])[0],
                                   (strs + ['', ''])[1][:30], rest[:56]))
