#!/usr/bin/env python3
"""Table recovery for I2JPipeline.exe: DW_TAG_variable addresses + PE bytes.

Companion to dwarf_parse.py (imports it via importlib from this directory;
run with: python -I scripts/dwarf_tables.py <pe-file> <dwarf_out_dir> <tables_out.txt>
No third-party deps.  Treats the PE as read-only.

For every DW_TAG_variable with a DW_OP_addr location (file-scope object or
block-scope static) it reports, per CU:
  name  decl_file:decl_line  DWARF type (rendered)  size  VA  ->  hex bytes
read back from the PE image at that VA (.bss-style gaps read as zeros), and
additionally decodes the known static-table shapes into C initializer text:
  * GEnumValue[]        (struct _GEnumValue: value, value_name, value_nick)
  * DbyChanMapEnt[]     (struct _anon_c5ecb: chan_mask, dby_order[6], acmod, lfe)
  * TwcGstDbyCopyEnt[]  (struct _anon_f9627: fmt, chans, pcm_copy)
  * GstStaticPadTemplate(struct _GstStaticPadTemplate)
Pointers are read as image VAs and resolved to the C string / function name
they designate (the PE stores final VAs; image base 0x400000, no ASLR).

The decoded initializers were used to fill the static-data definitions in
src/TwcDbyDec.c and src/gstdbyenc.c (previously uninitialized decls).
"""
import importlib.util
import os
import struct
import sys


def load_dwarf_parse(here):
    spec = importlib.util.spec_from_file_location(
        "dwarf_parse", os.path.join(here, "dwarf_parse.py"))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def main():
    pe_path, dwarf_dir, out_path = sys.argv[1], sys.argv[2], sys.argv[3]
    here = os.path.dirname(os.path.abspath(__file__))
    dp = load_dwarf_parse(here)

    pe = dp.PE(pe_path)
    dw = dp.Dwarf(pe)
    dw.parse()

    # ---- indices ----------------------------------------------------------
    dies = {}           # absolute DIE offset -> die
    cu_of = {}          # absolute DIE offset -> cu dict
    for cu in dw.cus:
        for die in cu["dies"]:
            dies[die["off"]] = die
            cu_of[die["off"]] = cu

    def resolve(type_ref, cu):
        """cu-relative/absolute DWARF ref -> absolute DIE offset."""
        if not type_ref:
            return None
        form, val = type_ref
        return (cu["off"] + val) if form == "cu_ref" else val

    def die_name(off):
        d = dies.get(off)
        return dp.Dwarf.av(d, "name") if d else None

    def type_size(off):
        """byte size of the type DIE at off (arrays computed from subranges)."""
        d = dies.get(off)
        if d is None:
            return None
        t = d["tag"]
        if t in ("base_type", "structure_type", "union_type", "class_type",
                 "enumeration_type"):
            return dp.Dwarf.av(d, "byte_size")
        if t in ("pointer_type", "reference_type"):
            return 4
        if t in ("const_type", "volatile_type", "restrict_type", "packed_type"):
            return type_size(resolve(d["attrs"].get("type"), cu_of[off]))
        if t == "typedef":
            return type_size(resolve(d["attrs"].get("type"), cu_of[off]))
        if t == "array_type":
            elem = type_size(resolve(d["attrs"].get("type"), cu_of[off]))
            n = 1
            for cd in cu_of[off]["dies"]:
                if cd["tag"] == "subrange_type" and cd.get("parent") == off:
                    ub = dp.Dwarf.av(cd, "upper_bound")
                    cnt = dp.Dwarf.av(cd, "count")
                    n *= (cnt if cnt is not None else (ub + 1 if ub is not None else 0))
            return elem * n if elem else None
        return None

    def type_desc(off, depth=0):
        d = dies.get(off)
        if d is None or depth > 6:
            return "?"
        t = d["tag"]
        nm = dp.Dwarf.av(d, "name")
        if t == "base_type":
            return nm or "<base>"
        if t == "typedef":
            return nm or "typedef"
        if t == "enumeration_type":
            return "enum " + (nm or "?")
        if t in ("structure_type", "union_type", "class_type"):
            return t.split("_")[0] + " " + (nm or "<anon>")
        if t == "pointer_type":
            return type_desc(resolve(d["attrs"].get("type"), cu_of[off]), depth + 1) + " *"
        if t in ("const_type", "volatile_type"):
            return t.split("_")[0] + " " + type_desc(resolve(d["attrs"].get("type"), cu_of[off]), depth + 1)
        if t == "array_type":
            elem = type_desc(resolve(d["attrs"].get("type"), cu_of[off]), depth + 1)
            dims = ""
            for cd in cu_of[off]["dies"]:
                if cd["tag"] == "subrange_type" and cd.get("parent") == off:
                    ub = dp.Dwarf.av(cd, "upper_bound")
                    cnt = dp.Dwarf.av(cd, "count")
                    n = cnt if cnt is not None else (ub + 1 if ub is not None else 0)
                    dims += "[%d]" % n
            return elem + " " + dims
        return t

    def type_tail_tag(off, depth=0):
        """strip typedef/const wrappers; return (tag, name, die_off) of the core."""
        d = dies.get(off)
        if d is None or depth > 8:
            return (None, None, None)
        t = d["tag"]
        if t == "typedef":
            return type_tail_tag(resolve(d["attrs"].get("type"), cu_of[off]), depth + 1)
        if t in ("const_type", "volatile_type", "restrict_type", "packed_type"):
            return type_tail_tag(resolve(d["attrs"].get("type"), cu_of[off]), depth + 1)
        return (t, dp.Dwarf.av(d, "name"), off)

    # ---- PE byte access ---------------------------------------------------
    sec_list = []   # (vaddr, vsize, rawaddr, rawsize)
    for name, (raddr, rsize, vaddr, vsize) in pe.sections.items():
        sec_list.append((vaddr, vsize, raddr, rsize))

    def va_bytes(va, n):
        rva = va - pe.imagebase
        for vaddr, vsize, raddr, rsize in sec_list:
            if vaddr <= rva < vaddr + max(vsize, rsize):
                if rsize == 0 or raddr == 0:
                    return b"\x00" * n          # .bss-style: zero-initialized
                off = raddr + (rva - vaddr)
                chunk = pe.data[off:off + n]
                if len(chunk) < n:
                    chunk += b"\x00" * (n - len(chunk))
                return chunk
        return b"\x00" * n

    def va_cstr(va):
        if va == 0:
            return None
        raw = va_bytes(va, 256)
        e = raw.find(b"\x00")
        return raw[:e].decode("latin1")

    # function names by VA (DWARF subprograms)
    funcs = {}
    for cu in dw.cus:
        for die in cu["dies"]:
            if die["tag"] == "subprogram":
                lo = dp.Dwarf.av(die, "low_pc")
                nm = dp.Dwarf.av(die, "name")
                if lo is not None and nm:
                    funcs[lo] = nm

    # enumerator names for enum types (e.g. GstAudioFormat)
    def enum_lookup(off):
        d = dies.get(off)
        if d is None or d["tag"] != "enumeration_type":
            return {}
        cu = cu_of[off]
        out = {}
        for cd in cu["dies"]:
            if cd["tag"] == "enumerator" and cd.get("parent") == off:
                out[dp.Dwarf.av(cd, "const_value")] = dp.Dwarf.av(cd, "name")
        return out

    def fmt_str(s):
        if s is None:
            return "NULL"
        return '"' + s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n") + '"'

    # ---- decoders ---------------------------------------------------------
    def dec_enum_values(off_core, nbytes, va):
        out = ["  /* GEnumValue[] %d bytes @ 0x%x (12-byte records) */" % (nbytes, va)]
        raw = va_bytes(va, nbytes)
        nent = nbytes // 12
        for i in range(nent):
            v, pn, pnn = struct.unpack_from("<III", raw, i * 12)
            if v == 0 and pn == 0 and pnn == 0:
                out.append("  { 0, NULL, NULL },  /* terminator */")
                break
            out.append("  { %d, %s, %s }," % (v, fmt_str(va_cstr(pn)), fmt_str(va_cstr(pnn))))
        return out

    def dec_chan_map(off_core, nbytes, va):
        out = ["  /* DbyChanMapEnt[] %d bytes @ 0x%x (16-byte records) */" % (nbytes, va)]
        raw = va_bytes(va, nbytes)
        for i in range(nbytes // 16):
            mask, = struct.unpack_from("<Q", raw, i * 16)
            order = struct.unpack_from("6b", raw, i * 16 + 8)
            acmod = struct.unpack_from("b", raw, i * 16 + 14)[0]
            lfe = struct.unpack_from("b", raw, i * 16 + 15)[0]
            out.append("  { 0x%xULL, {%s}, %d, %d }," % (
                mask, ", ".join(str(x) for x in order), acmod, lfe))
        return out

    def dec_copy_lut(off_core, nbytes, va):
        out = ["  /* TwcGstDbyCopyEnt[] %d bytes @ 0x%x (12-byte records) */" % (nbytes, va)]
        raw = va_bytes(va, nbytes)
        core = dies.get(off_core)
        fmt_enum = {}
        if core is not None and core["tag"] == "structure_type":
            for cd in cu_of[off_core]["dies"]:
                if cd["tag"] == "member" and cd.get("parent") == off_core:
                    if dp.Dwarf.av(cd, "name") == "fmt":
                        tr = resolve(cd["attrs"].get("type"), cu_of[off_core])
                        t2, _, off2 = type_tail_tag(tr)
                        if t2 == "enumeration_type":
                            fmt_enum = enum_lookup(off2)
        for i in range(nbytes // 12):
            fmt, chans, fn = struct.unpack_from("<III", raw, i * 12)
            fnm = funcs.get(fn, None)
            out.append("  { %s, %d, %s },  /* fmt=%d fn=0x%x */" % (
                fmt_enum.get(fmt, str(fmt)), chans,
                fnm if fnm else "0x%x" % fn, fmt, fn))
        return out

    def dec_static_pad_template(off_core, nbytes, va):
        # struct _GstStaticPadTemplate (36B, DWARF gstpadtemplate.h:152):
        #   name_template, direction, presence,
        #   static_caps { GstCaps *caps, string, _gst_reserved[4] }  (24B)
        out = ["  /* GstStaticPadTemplate %d bytes @ 0x%x */" % (nbytes, va)]
        raw = va_bytes(va, nbytes)
        name_p, direction, presence = struct.unpack_from("<III", raw, 0)
        caps_p, s_p = struct.unpack_from("<II", raw, 12)
        reserved = struct.unpack_from("<4I", raw, 20)
        out.append("  %s,  /* name_template @0x%x */" % (fmt_str(va_cstr(name_p)), name_p))
        out.append("  %d,  /* direction (GstPadDirection: GST_PAD_SRC=1, GST_PAD_SINK=2 in this build) */" % direction)
        out.append("  %d,  /* presence (GstPadPresence) */" % presence)
        out.append("  {  /* static_caps (GstStaticCaps, 24B) */")
        out.append("    %s,  /* GstCaps *caps */" % ("0x%x" % caps_p if caps_p else "NULL"))
        out.append("    %s,  /* string @0x%x */" % (fmt_str(va_cstr(s_p)), s_p))
        out.append("    { %s },  /* _gst_reserved[4] */" % ", ".join("0x%x" % w for w in reserved))
        out.append("  },")
        return out

    DECODERS = {
        "_GEnumValue": ("GEnumValue", dec_enum_values),
        "GEnumValue": ("GEnumValue", dec_enum_values),
        "_anon_c5ecb": ("DbyChanMapEnt", dec_chan_map),
        "DbyChanMapEnt": ("DbyChanMapEnt", dec_chan_map),
        "_anon_f9627": ("TwcGstDbyCopyEnt", dec_copy_lut),
        "TwcGstDbyCopyEnt": ("TwcGstDbyCopyEnt", dec_copy_lut),
        "_GstStaticPadTemplate": ("GstStaticPadTemplate", dec_static_pad_template),
        "GstStaticPadTemplate": ("GstStaticPadTemplate", dec_static_pad_template),
    }

    def type_chain(off, depth=0):
        """Walk typedef/qualifier chain; return (names, core_tag, core_off)."""
        d = dies.get(off)
        if d is None or depth > 8:
            return ([], None, None)
        t = d["tag"]
        nm = dp.Dwarf.av(d, "name")
        if t == "typedef":
            names, tag, core = type_chain(resolve(d["attrs"].get("type"), cu_of[off]), depth + 1)
            return ([nm] + names, tag, core)
        if t in ("const_type", "volatile_type", "restrict_type", "packed_type"):
            return type_chain(resolve(d["attrs"].get("type"), cu_of[off]), depth + 1)
        return ([nm] if nm else [], t, off)

    def find_decoder(off):
        names, tag, core = type_chain(off)
        for nm in names + [tag]:
            if nm in DECODERS:
                return DECODERS[nm], core
        return None, core

    # ---- walk globals -----------------------------------------------------
    lines = []
    lines.append("")
    lines.append("=== DW_TAG_variable statics: VA + PE bytes (scripts/dwarf_tables.py) ===")
    lines.append("PE: %s  imagebase 0x%x" % (pe_path, pe.imagebase))
    lines.append("Each entry: CU / name / decl_file:line / DWARF type / size / VA / raw bytes")
    lines.append("Byte dumps truncated to 64 bytes per object; full contents were decoded")
    lines.append("into C initializers for the known table shapes (see decoder output).")
    n_all = 0
    for cu in dw.cus:
        root = cu["dies"][0] if cu["dies"] else None
        cu_name = dp.Dwarf.av(root, "name", "?") if root else "?"
        files = dw.line_files.get(dp.Dwarf.av(root, "stmt_list")) if root else None
        if files is None and root is not None:
            try:
                files = dw.parse_line_header(dp.Dwarf.av(root, "stmt_list"))
            except Exception:
                files = None
        rows = []
        for die in cu["dies"]:
            if die["tag"] != "variable":
                continue
            nm = dp.Dwarf.av(die, "name") or ""
            if not nm or nm.startswith("__"):   # __FUNCTION__ / __PRETTY_FUNCTION__
                continue
            loc = dp.Dwarf.av(die, "location")
            addr = dp.decode_var_loc(cu.get("addr_size", 4), loc)
            if addr is None:
                continue
            if nm == "g_define_type_id__volatile":
                continue
            tr = resolve(die["attrs"].get("type"), cu)
            size = type_size(tr) or 0
            raw = va_bytes(addr, min(size, 64) if size else 16)
            idx = dp.Dwarf.av(die, "decl_file")
            dfile = files[idx] if files and idx is not None and idx < len(files) else "?"
            rows.append((nm, dfile, dp.Dwarf.av(die, "decl_line"), type_desc(tr),
                         size, addr, raw, tr))
        if not rows:
            continue
        lines.append("")
        lines.append("--- CU %s ---" % cu_name)
        for (nm, dfile, dline, td, size, addr, raw, tr) in rows:
            n_all += 1
            lines.append("%s  %s:%s  type=%s  size=%d  VA=0x%x  bytes=%s" % (
                nm, dfile, dline, td, size, addr, raw.hex()))
            t2, tnm, off_core = type_tail_tag(tr)
            if t2 == "array_type":
                elem_off = resolve(dies[off_core]["attrs"].get("type"), cu_of[off_core])
                dec, elem_core = find_decoder(elem_off)
                if dec is not None and size:
                    cname, fn = dec
                    esize = type_size(elem_core) or 1
                    lines.append("  decoded %s[%d] = {" % (cname, size // esize))
                    lines.extend(fn(elem_core, size, addr))
                    lines.append("};")
            else:
                dec, core = find_decoder(tr)
                if dec is not None and size:
                    cname, fn = dec
                    lines.append("  decoded %s = {" % cname)
                    lines.extend(fn(core, size, addr))
                    lines.append("};")

    lines.append("")
    lines.append("total static objects dumped: %d" % n_all)
    text = "\n".join(lines) + "\n"

    os.makedirs(os.path.dirname(os.path.abspath(out_path)), exist_ok=True)
    with open(out_path, "a", encoding="utf-8") as f:
        f.write(text)
    print("wrote %d static objects to %s" % (n_all, out_path))


if __name__ == "__main__":
    main()
