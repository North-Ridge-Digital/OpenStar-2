#!/usr/bin/env python3
# PE import-table dump for I2JPipeline.exe / I2jPipelineUtil.exe (build-scaffold
# verification step).  Usage:  python -I dump_imports.py <pe> [<pe> ...]
import sys
import pefile

def dump(path):
    pe = pefile.PE(path, fast_load=True)
    pe.parse_data_directories(
        directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
    print(f"=== {path}")
    print(f"Machine: 0x{pe.FILE_HEADER.Machine:04x}  "
          f"({'i386' if pe.FILE_HEADER.Machine == 0x14c else 'other'})  "
          f"Subsystem: {pe.OPTIONAL_HEADER.Subsystem}")
    total = 0
    for entry in pe.DIRECTORY_ENTRY_IMPORT:
        dll = entry.dll.decode("ascii", "replace")
        names = []
        for imp in entry.imports:
            if imp.name:
                names.append(imp.name.decode("ascii", "replace"))
            else:
                names.append(f"ord#{imp.ordinal}")
        total += len(names)
        print(f"  {dll}  ({len(names)} imports)")
        for n in names:
            print(f"      {n}")
    print(f"  TOTAL imported symbols: {total}")
    print()

for p in sys.argv[1:]:
    dump(p)
