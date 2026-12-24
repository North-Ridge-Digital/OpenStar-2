"""Read DataTime's original tables; use only on the workspace DataTime DB."""
import ida_auto, ida_bytes, ida_pro, idc

ida_auto.auto_wait()
with open(idc.ARGV[1], "w", encoding="utf-8") as out:
    for name, address, count in (("months", 0x10006004, 12),
                                  ("days", 0x10006038, 7),
                                  ("offsets", 0x10006058, 6)):
        for index in range(count):
            pointer = ida_bytes.get_dword(address + 4 * index)
            out.write(f"{name}[{index}] @{pointer:08x}: {idc.get_strlit_contents(pointer)!r}\n")
    out.write("HOUR_SHORT address arithmetic (tables initialized by onInit):\n")
    # Resolve disassembler labels to prove that the afternoon expressions
    # refer back into the two 13-entry hour tables, not RTTI text.
    symbols = {name: idc.get_name_ea_simple(name) for name in
               ("hours", "hoursZero", "aAvvizplugindat")}
    out.write(repr(symbols) + "\n")
    for hour in (0, 11, 12, 13, 23):
        plain = symbols["hours"] + hour * 4 if hour < 12 else symbols["aAvvizplugindat"] + 16 + hour * 4
        padded = symbols["hoursZero"] + 1 + hour * 4 if hour < 12 else symbols["hours"] + 5 + hour * 4
        out.write(f"hour={hour} plain={plain:08x} hours_index={(plain-symbols['hours'])//4} "
                  f"padded={padded:08x} hoursZero_index={(padded-symbols['hoursZero']-1)//4}\n")
ida_pro.qexit(0)
