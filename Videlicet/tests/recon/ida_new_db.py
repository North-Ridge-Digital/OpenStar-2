"""Creates an IDA database for a binary (run on a COPY of the binary in a scratch directory: idalib writes the .i64 next to it).
usage: python -I ida_new_db.py <binary copy> """
import sys

import idapro

idapro.enable_console_messages(False)
path = sys.argv[1]
if idapro.open_database(path, run_auto_analysis=True) != 0:
    print("open failed")
    sys.exit(1)
import ida_auto, ida_funcs, idautils

ida_auto.auto_wait()
count = len(list(idautils.Functions()))
print("functions:", count)
idapro.close_database(True)
