import ida_auto, ida_pro, idautils, idc
ida_auto.auto_wait()
with open(idc.ARGV[1], "w", encoding="utf-8") as out:
    for ea, name in idautils.Names():
        if any(part.lower() in name.lower() for part in idc.ARGV[2:]):
            out.write(f"{ea:08x} {name}\n")
ida_pro.qexit(0)
