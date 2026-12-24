#!/usr/bin/env python3
"""Word dump of the cards' flat vmlinux image with each word annotated: kallsyms name for
text addresses, the string for pointers to C strings.

    usage: python tools/kernel/flatdump.py <kernel.gz> <syms.tsv> 0xSTART 0xLEN
"""
import sys
sys.path.insert(0, __import__('os').path.dirname(__file__))
from flatdis import Image, BASE

img = Image(sys.argv[1], sys.argv[2])
a0, n = int(sys.argv[3], 16), int(sys.argv[4], 16)
for a in range(a0, a0 + n, 4):
    w = img.u32(a)
    note = ''
    if img.inimg(w):
        s = img.cstr(w)
        note = repr(s) if s is not None else (img.name_of(w) if img.is_text(w) else '-> 0x%08x' % w)
    elif BASE + len(img.b) <= w < BASE + 0x400000:
        note = '-> bss'
    print('%08x  %08x  %s' % (a, w, note))
