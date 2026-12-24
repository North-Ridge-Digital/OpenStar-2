"""Print the bytes (hex) and the C string at addresses of a database COPY (idalib, closes without saving).

usage: python ida_bytes_at.py <db copy> <hex address> [...]
"""
import sys

import idapro

idapro.enable_console_messages(False)
if idapro.open_database(sys.argv[1], run_auto_analysis=False) != 0:
    print("open failed")
    sys.exit(1)
import ida_bytes

for a in sys.argv[2:]:
    ea = int(a, 16)
    raw = ida_bytes.get_bytes(ea, 16) or b""
    end = raw.find(b"\0")
    print("%08X %s | %r" % (ea, raw.hex(), raw[: end if end >= 0 else 16].decode("latin-1")))
idapro.close_database(False)
