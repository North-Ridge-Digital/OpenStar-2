"""Patch dwarf_parse.py's DW_TAG/DW_AT tables from the canonical generated tables."""
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
src_path = os.path.join(HERE, "dwarf_parse.py")
tabs_path = os.path.join(HERE, "tables_generated.txt")

src = open(src_path, encoding="utf-8").read()
tabs = open(tabs_path, encoding="utf-8-sig").read().replace("﻿", "")
tag_block, at_block = tabs.split("=== DW_AT ===")
tag_block = tag_block.replace("=== DW_TAG ===", "").strip().rstrip(",")
at_block = at_block.strip().rstrip(",")

src = re.sub(
    r"DW_TAG = \{.*?\n\}",
    "DW_TAG = {\n" + tag_block + ",\n}",
    src, count=1, flags=re.S)
src = re.sub(
    r"DW_AT = \{.*?\n\}",
    "DW_AT = {\n" + at_block + ",\n}",
    src, count=1, flags=re.S)
# generated names are lowercase; fix the linkage-name probe accordingly
src = src.replace('Dwarf.av(die, "MIPS_linkage_name")', 'Dwarf.av(die, "mips_linkage_name")')
open(src_path, "w", encoding="utf-8").write(src)
print("patched DW_TAG/DW_AT tables OK")
