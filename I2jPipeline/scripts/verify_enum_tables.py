#!/usr/bin/env python
# verify_enum_tables.py -- walks every GEnumValue table recovered in the
# review-fix pass and prints value/name/nick decoded straight from the PE,
# so the C initializers in src/ can be diffed against binary truth.
import os, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import importlib.util
spec = importlib.util.spec_from_file_location("vr", os.path.join(HERE, "verify_review.py"))
vr = importlib.util.module_from_spec(spec)
spec.loader.exec_module(vr)

# (file, symbol, VA) pairs exactly as declared in src/TwcDbyDec.c / src/gstdbyenc.c
TABLES = [
    ("TwcDbyDec",  "enum_values_47605", 0x49f100),
    ("TwcDbyDec",  "enum_values_47610", 0x49f1c0),
    ("gstdbyenc",  "enum_values_46789", 0x49aac0),
    ("gstdbyenc",  "enum_values_46794", 0x49ab60),
    ("gstdbyenc",  "enum_values_46799", 0x49aba0),
    ("gstdbyenc",  "enum_values_46804", 0x49ac40),
    ("gstdbyenc",  "enum_values_46809", 0x49acc0),
    ("gstdbyenc",  "enum_values_46814", 0x49ad60),
    ("gstdbyenc",  "enum_values_46819", 0x49ade0),
    ("gstdbyenc",  "enum_values_46824", 0x49ae60),
    ("gstdbyenc",  "enum_values_46829", 0x49af00),
    ("gstdbyenc",  "enum_values_46834", 0x49af60),
    ("gstdbyenc",  "enum_values_46839", 0x49afc0),
    ("gstdbyenc",  "enum_values_46844", 0x49b080),
    ("gstdbyenc",  "enum_values_46849", 0x49b120),
    ("gstdbyenc",  "enum_values_46854", 0x49b280),
    ("gstdbyenc",  "enum_values_46859", 0x49b4c0),
    ("gstdbyenc",  "enum_values_46864", 0x49b5e0),
]

for cu, sym, va in TABLES:
    print("== %s %s @ 0x%08x ==" % (cu, sym, va))
    a = va
    while True:
        value, nptr, kptr = struct.unpack_from("<III", vr.DATA, vr.va2off(a)[0])
        if nptr == 0 and kptr == 0:
            break
        name = vr.cstr(nptr) if nptr else None
        nick = vr.cstr(kptr) if kptr else None
        print("  { %2d, %-45r, %r }  name@0x%08x nick@0x%08x" % (value, name, nick, nptr, kptr))
        a += 12
