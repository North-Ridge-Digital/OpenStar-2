import ida_auto, ida_bytes, ida_pro, idautils, idc
ida_auto.auto_wait()
with open(idc.ARGV[1], "w", encoding="utf-8") as out:
    for ea, name in idautils.Names():
        for token, count in (("adays",7),("days",7),("amonths",12),("months",12),("am_pm_short",2),("am_pm",2)):
            if name == token or name.startswith("?"+token+"@@"):
                out.write(name+" "+hex(ea)+"\n")
                for i in range(count):
                    ptr=ida_bytes.get_dword(ea+4*i)
                    out.write(repr(idc.get_strlit_contents(ptr))+"\n")
                break
ida_pro.qexit(0)
