#!/usr/bin/env python3
"""DWARF harvester for I2JPipeline.exe (PE32, MinGW/GCC, DWARF 32-bit).

Reads the PE's DWARF sections and emits:
  - cu_manifest.json : CUs (original source files) with functions (name, va range, decl file/line)
  - dwarf_types.json: raw DIE dump of struct/union/typedef/enum types + subprogram prototypes

Run with: python -I dwarf_parse.py <pe-file> <out-dir>
No third-party deps. Treats input as read-only.
"""
import json
import struct
import sys
import os

# ---- DWARF constants ----
DW_TAG = {
0x0000: "null", 0x0001: "array_type", 0x0002: "class_type",
    0x0003: "entry_point", 0x0004: "enumeration_type", 0x0005: "formal_parameter",
    0x0006: "global_subroutine", 0x0007: "global_variable", 0x0008: "imported_declaration",
    0x000a: "label", 0x000b: "lexical_block", 0x000c: "local_variable",
    0x000d: "member", 0x000f: "pointer_type", 0x0010: "reference_type",
    0x0011: "compile_unit", 0x0012: "string_type", 0x0013: "structure_type",
    0x0014: "subroutine", 0x0015: "subroutine_type", 0x0016: "typedef",
    0x0017: "union_type", 0x0018: "unspecified_parameters", 0x0019: "variant",
    0x001a: "common_block", 0x001b: "common_inclusion", 0x001c: "inheritance",
    0x001d: "inlined_subroutine", 0x001e: "module", 0x001f: "ptr_to_member_type",
    0x0020: "set_type", 0x0021: "subrange_type", 0x0022: "with_stmt",
    0x0023: "access_declaration", 0x0024: "base_type", 0x0025: "catch_block",
    0x0026: "const_type", 0x0027: "constant", 0x0028: "enumerator",
    0x0029: "file_type", 0x002a: "friend", 0x002b: "namelist",
    0x002c: "namelist_item", 0x002d: "packed_type", 0x002e: "subprogram",
    0x002f: "template_type_param", 0x0030: "template_value_param", 0x0031: "thrown_type",
    0x0032: "try_block", 0x0033: "variant_part", 0x0034: "variable",
    0x0035: "volatile_type", 0x0036: "dwarf_procedure", 0x0037: "restrict_type",
    0x0038: "interface_type", 0x0039: "namespace", 0x003a: "imported_module",
    0x003b: "unspecified_type", 0x003c: "partial_unit", 0x003d: "imported_unit",
    0x003e: "mutable_type", 0x003f: "condition", 0x0040: "shared_type",
    0x0041: "type_unit", 0x0042: "rvalue_reference_type", 0x0043: "template_alias",
    0x0044: "coarray_type", 0x0045: "generic_subrange", 0x0046: "dynamic_type",
    0x0047: "atomic_type", 0x0048: "call_site", 0x0049: "call_site_parameter",
    0x004a: "skeleton_unit", 0x004b: "immutable_type", 0x4080: "lo_user",
    0x4106: "gnu_template_template_param", 0x4107: "gnu_template_parameter_pack", 0x4108: "gnu_formal_parameter_pack",
    0x4109: "gnu_call_site", 0x410a: "gnu_call_site_parameter", 0x4200: "apple_property",
    0xffff: "hi_user",
}
DW_AT = {
0x0000: "null", 0x0001: "sibling", 0x0002: "location",
    0x0003: "name", 0x0005: "fund_type", 0x0006: "mod_fund_type",
    0x0007: "user_def_type", 0x0008: "mod_u_d_type", 0x0009: "ordering",
    0x000a: "subscr_data", 0x000b: "byte_size", 0x000c: "bit_offset",
    0x000d: "bit_size", 0x000f: "element_list", 0x0010: "stmt_list",
    0x0011: "low_pc", 0x0012: "high_pc", 0x0013: "language",
    0x0014: "member", 0x0015: "discr", 0x0016: "discr_value",
    0x0017: "visibility", 0x0018: "import", 0x0019: "string_length",
    0x001a: "common_reference", 0x001b: "comp_dir", 0x001c: "const_value",
    0x001d: "containing_type", 0x001e: "default_value", 0x001f: "friends",
    0x0020: "inline", 0x0021: "is_optional", 0x0022: "lower_bound",
    0x0023: "program", 0x0024: "private", 0x0025: "producer",
    0x0026: "protected", 0x0027: "prototyped", 0x0028: "public",
    0x0029: "pure_virtual", 0x002a: "return_addr", 0x002c: "start_scope",
    0x002e: "bit_stride", 0x002f: "upper_bound", 0x0030: "virtual",
    0x0031: "abstract_origin", 0x0032: "accessibility", 0x0033: "address_class",
    0x0034: "artificial", 0x0035: "base_types", 0x0036: "calling_convention",
    0x0037: "count", 0x0038: "data_member_location", 0x0039: "decl_column",
    0x003a: "decl_file", 0x003b: "decl_line", 0x003c: "declaration",
    0x003d: "discr_list", 0x003e: "encoding", 0x003f: "external",
    0x0040: "frame_base", 0x0041: "friend", 0x0042: "identifier_case",
    0x0043: "macro_info", 0x0044: "namelist_item", 0x0045: "priority",
    0x0046: "segment", 0x0047: "specification", 0x0048: "static_link",
    0x0049: "type", 0x004a: "use_location", 0x004b: "variable_parameter",
    0x004c: "virtuality", 0x004d: "vtable_elem_location", 0x004e: "allocated",
    0x004f: "associated", 0x0050: "data_location", 0x0051: "byte_stride",
    0x0052: "entry_pc", 0x0053: "use_utf8", 0x0054: "extension",
    0x0055: "ranges", 0x0056: "trampoline", 0x0057: "call_column",
    0x0058: "call_file", 0x0059: "call_line", 0x005a: "description",
    0x005b: "binary_scale", 0x005c: "decimal_scale", 0x005d: "small",
    0x005e: "decimal_sign", 0x005f: "digit_count", 0x0060: "picture_string",
    0x0061: "mutable", 0x0062: "threads_scaled", 0x0063: "explicit",
    0x0064: "object_pointer", 0x0065: "endianity", 0x0066: "elemental",
    0x0067: "pure", 0x0068: "recursive", 0x0069: "signature",
    0x006a: "main_subprogram", 0x006b: "data_bit_offset", 0x006c: "const_expr",
    0x006d: "enum_class", 0x006e: "linkage_name", 0x006f: "string_length_bit_size",
    0x0070: "string_length_byte_size", 0x0071: "rank", 0x0072: "str_offsets_base",
    0x0073: "addr_base", 0x0074: "rnglists_base", 0x0076: "dwo_name",
    0x0077: "reference", 0x0078: "rvalue_reference", 0x0079: "macros",
    0x007a: "call_all_calls", 0x007b: "call_all_source_calls", 0x007c: "call_all_tail_calls",
    0x007d: "call_return_pc", 0x007e: "call_value", 0x007f: "call_origin",
    0x0080: "call_parameter", 0x0081: "call_pc", 0x0082: "call_tail_call",
    0x0083: "call_target", 0x0084: "call_target_clobbered", 0x0085: "call_data_location",
    0x0086: "call_data_value", 0x0087: "noreturn", 0x0088: "alignment",
    0x0089: "export_symbols", 0x008a: "deleted", 0x008b: "defaulted",
    0x008c: "loclists_base", 0x2001: "mips_fde", 0x2002: "mips_loop_begin",
    0x2003: "mips_tail_loop_begin", 0x2004: "mips_epilog_begin", 0x2005: "mips_loop_unroll_factor",
    0x2006: "mips_software_pipeline_depth", 0x2007: "mips_linkage_name", 0x2008: "mips_stride",
    0x2009: "mips_abstract_name", 0x200a: "mips_clone_origin", 0x200b: "mips_has_inlines",
    0x200c: "mips_stride_byte", 0x200d: "mips_stride_elem", 0x200e: "mips_ptr_dopetype",
    0x200f: "mips_allocatable_dopetype", 0x2010: "mips_assumed_shape_dopetype", 0x2011: "mips_assumed_size",
    0x2014: "hp_opt_level", 0x2101: "sf_names", 0x2102: "src_info",
    0x2103: "mac_info", 0x2104: "src_coords", 0x2105: "body_begin",
    0x2106: "body_end", 0x2107: "gnu_vector", 0x210f: "gnu_odr_signature",
    0x2110: "gnu_template_name", 0x2111: "gnu_call_site_value", 0x2112: "gnu_call_site_data_value",
    0x2113: "gnu_call_site_target", 0x2114: "gnu_call_site_target_clobbered", 0x2115: "gnu_tail_call",
    0x2116: "gnu_all_tail_call_sites", 0x2117: "gnu_all_call_sites", 0x2118: "gnu_all_source_call_sites",
    0x2119: "gnu_macros", 0x211a: "gnu_deleted", 0x2130: "gnu_dwo_name",
    0x2131: "gnu_dwo_id", 0x2132: "gnu_ranges_base", 0x2133: "gnu_addr_base",
    0x2134: "gnu_pubnames", 0x2135: "gnu_pubtypes", 0x2136: "gnu_discriminator",
    0x2137: "gnu_locviews", 0x2138: "gnu_entry_view", 0x3e00: "llvm_include_path",
    0x3e01: "llvm_config_macros", 0x3e02: "llvm_isysroot", 0x3e03: "llvm_tag_offset",
    0x3e07: "llvm_apinotes", 0x3fe1: "apple_optimized", 0x3fe2: "apple_flags",
    0x3fe3: "apple_isa", 0x3fe4: "apple_block", 0x3fe5: "apple_major_runtime_vers",
    0x3fe6: "apple_runtime_class", 0x3fe7: "apple_omit_frame_ptr", 0x3fe8: "apple_property_name",
    0x3fe9: "apple_property_getter", 0x3fea: "apple_property_setter", 0x3feb: "apple_property_attribute",
    0x3fec: "apple_objc_complete_type", 0x3fed: "apple_property", 0x3fee: "apple_objc_direct",
    0x3fef: "apple_sdk",
}
DW_FORM = {
    0x01: "addr", 0x03: "block2", 0x04: "block4", 0x05: "data2", 0x06: "data4", 0x07: "data8",
    0x08: "string", 0x09: "block", 0x0a: "block1", 0x0b: "data1", 0x0c: "flag", 0x0d: "sdata",
    0x0e: "strp", 0x0f: "udata", 0x10: "ref_addr", 0x11: "ref1", 0x12: "ref2", 0x13: "ref4",
    0x14: "ref8", 0x15: "ref_udata", 0x16: "indirect", 0x17: "sec_offset", 0x18: "exprloc",
    0x19: "flag_present", 0x1a: "strx", 0x1b: "addrx", 0x1c: "ref_sup4", 0x1d: "strp_sup",
    0x1e: "data16", 0x1f: "line_strp", 0x20: "ref_sig8", 0x21: "implicit_const",
    0x22: "loclistx", 0x23: "rnglistx", 0x24: "ref_sup8", 0x25: "strx1", 0x26: "strx2",
    0x27: "strx3", 0x28: "strx4", 0x29: "addrx1", 0x2a: "addrx2", 0x2b: "addrx3", 0x2c: "addrx4",
    0x1f01: "GNU_addr_index", 0x1f02: "GNU_str_index", 0x1f20: "GNU_ref_alt", 0x1f21: "GNU_strp_alt",
}
DW_LANG = {0x0001: "C89", 0x0002: "C", 0x0003: "Ada83", 0x0004: "C_plus_plus", 0x0005: "Cobol74",
           0x0006: "Cobol85", 0x0007: "Fortran77", 0x0008: "Fortran90", 0x0009: "Modula2",
           0x000b: "Java", 0x000c: "C99", 0x000d: "Ada95", 0x000e: "Fortran95", 0x000f: "PLI",
           0x0010: "ObjC", 0x0011: "ObjC_plus_plus", 0x0012: "UPC", 0x0013: "D"}


class PE:
    def __init__(self, path):
        self.path = path
        with open(path, "rb") as f:
            self.data = f.read()
        d = self.data
        assert d[:2] == b"MZ", "not MZ"
        e_lfanew = struct.unpack_from("<I", d, 0x3C)[0]
        assert d[e_lfanew:e_lfanew + 4] == b"PE\0\0", "not PE"
        coff = e_lfanew + 4
        self.nsect = struct.unpack_from("<H", d, coff + 2)[0]
        opt_size = struct.unpack_from("<H", d, coff + 16)[0]
        opt = coff + 20
        magic = struct.unpack_from("<H", d, opt)[0]
        assert magic == 0x10b, "not PE32"
        self.imagebase = struct.unpack_from("<I", d, opt + 28)[0]
        # COFF symbol table + string table (long section names live there as "/N")
        ptr_symtab = struct.unpack_from("<I", d, coff + 8)[0]
        nsyms = struct.unpack_from("<I", d, coff + 12)[0]
        self.strtab = d[ptr_symtab + nsyms * 18:] if ptr_symtab else b""

        def sec_name(raw8):
            name = raw8.rstrip(b"\0")
            if name.startswith(b"/"):
                off = int(name[1:])
                e = self.strtab.find(b"\0", off)
                return self.strtab[off:e].decode("ascii", "replace")
            return name.decode("ascii", "replace")

        self.sections = {}
        sect = opt + opt_size
        for i in range(self.nsect):
            off = sect + i * 40
            name = sec_name(d[off:off + 8])
            vsize, vaddr, rsize, raddr = struct.unpack_from("<IIII", d, off + 8)
            self.sections[name] = (raddr, rsize, vaddr, vsize)

    def sec(self, name):
        if name in self.sections:
            raddr, rsize, _, vsize = self.sections[name]
            raw = self.data[raddr:raddr + rsize]
            # file padding: logical content is vsize when it fits in raw data
            if 0 < vsize <= len(raw):
                return raw[:vsize]
            return raw
        return b""


class Buf:
    def __init__(self, data, base_off=0):
        self.d = data
        self.p = 0
        self.base = base_off

    def u8(self):
        v = self.d[self.p]; self.p += 1; return v

    def u16(self):
        v = struct.unpack_from("<H", self.d, self.p)[0]; self.p += 2; return v

    def u32(self):
        v = struct.unpack_from("<I", self.d, self.p)[0]; self.p += 4; return v

    def u64(self):
        v = struct.unpack_from("<Q", self.d, self.p)[0]; self.p += 8; return v

    def sleb(self):
        result = 0; shift = 0
        while True:
            b = self.u8()
            result |= (b & 0x7F) << shift
            shift += 7
            if not (b & 0x80):
                break
        if b & 0x40:
            result -= 1 << shift
        return result

    def uleb(self):
        result = 0; shift = 0
        while True:
            b = self.u8()
            result |= (b & 0x7F) << shift
            shift += 7
            if not (b & 0x80):
                break
        return result

    def cstr(self):
        s = self.p
        while self.d[self.p] != 0:
            self.p += 1
        v = self.d[s:self.p].decode("utf-8", "replace")
        self.p += 1
        return v

    def bytes(self, n):
        v = self.d[self.p:self.p + n]; self.p += n; return v

    def eof(self):
        return self.p >= len(self.d)


def read_strp(debug_str, off):
    e = debug_str.find(b"\0", off)
    return debug_str[off:e].decode("utf-8", "replace")


class Dwarf:
    def __init__(self, pe):
        self.pe = pe
        self.debug_info = pe.sec(".debug_info")
        self.debug_abbrev = pe.sec(".debug_abbrev")
        self.debug_str = pe.sec(".debug_str")
        self.debug_line = pe.sec(".debug_line")
        self.debug_loc = pe.sec(".debug_loc")
        self.debug_aranges = pe.sec(".debug_aranges")
        self.debug_ranges = pe.sec(".debug_ranges")
        self.cus = []
        self.dies = {}          # cu-relative? use absolute DIE file offset -> dict
        self.line_files = {}    # stmt_list offset -> [file names 1-based]

    # ---------- abbrev ----------
    def parse_abbrevs(self, off):
        b = Buf(self.debug_abbrev)
        b.p = off
        table = {}
        while True:
            code = b.uleb()
            if code == 0:
                break
            tag = b.uleb()
            has_children = b.u8()
            attrs = []
            while True:
                at = b.uleb()
                form = b.uleb()
                impl = None
                if form == 0x21:  # implicit_const
                    impl = b.sleb()
                if at == 0 and form == 0:
                    break
                attrs.append((at, form, impl))
            table[code] = (DW_TAG.get(tag, "tag_0x%x" % tag), has_children, attrs)
        return table

    # ---------- forms ----------
    def read_form(self, b, form, impl, cu):
        if form == 0x16:  # indirect
            form = b.uleb()
            return self.read_form(b, form, None, cu)
        if form == 0x21:  # implicit_const
            return ("const", impl)
        if form == 0x01:  # addr
            return ("addr", b.u32())
        if form == 0x05:
            return ("int", b.u16())
        if form == 0x06:
            return ("int", b.u32())
        if form == 0x07:
            return ("int", b.u64())
        if form == 0x0b:
            return ("int", b.u8())
        if form == 0x0c:
            return ("flag", b.u8())
        if form == 0x19:
            return ("flag", 1)
        if form == 0x0d:
            return ("int", b.sleb())
        if form == 0x0f:
            return ("int", b.uleb())
        if form == 0x08:  # string
            return ("str", b.cstr())
        if form == 0x0e:  # strp
            return ("str", read_strp(self.debug_str, b.u32()))
        if form == 0x10:  # ref_addr (32-bit DWARF => 4 bytes)
            return ("ref", b.u32())
        if form == 0x11:
            return ("cu_ref", b.u8())
        if form == 0x12:
            return ("cu_ref", b.u16())
        if form == 0x13:
            return ("cu_ref", b.u32())
        if form == 0x14:
            return ("cu_ref", b.u64())
        if form == 0x15:
            return ("cu_ref", b.uleb())
        if form == 0x03:
            n = b.u16(); return ("block", b.bytes(n))
        if form == 0x04:
            n = b.u32(); return ("block", b.bytes(n))
        if form == 0x0a:
            n = b.u8(); return ("block", b.bytes(n))
        if form == 0x09:
            n = b.uleb(); return ("block", b.bytes(n))
        if form == 0x18:
            n = b.uleb(); return ("block", b.bytes(n))
        if form == 0x17:  # sec_offset
            return ("sec_off", b.u32())
        if form in (0x1f01, 0x1b):  # GNU_addr_index / addrx
            return ("addrx", b.uleb())
        if form in (0x1f02, 0x1a):  # GNU_str_index / strx
            return ("strx", b.uleb())
        if form == 0x1e:
            return ("block", b.bytes(16))
        if form == 0x1f:  # line_strp (DWARF5) — no .debug_line_str here likely
            return ("str", read_strp(self.pe.sec(".debug_line_str"), b.u32()))
        if form == 0x20:
            return ("int", b.u64())
        if form == 0x1f20:  # GNU_ref_alt
            return ("ref", b.u32())
        if form == 0x1f21:  # GNU_strp_alt
            return ("str", read_strp(self.pe.sec(".debug_str.alt"), b.u32()))
        raise ValueError("unhandled form 0x%x" % form)

    # ---------- .debug_line (just header + file table) ----------
    def parse_line_header(self, stmt_off):
        b = Buf(self.debug_line)
        b.p = stmt_off
        length = b.u32()
        end = b.p + length
        version = b.u16()
        if version >= 5:
            addr_size = b.u8(); seg_sel = b.u8()
        header_length = b.u32()
        header_end = b.p + header_length
        min_instr = b.u8()
        if version < 4:
            b.u8()  # default_is_stmt
        line_base = struct.unpack("b", bytes([b.u8()]))[0]
        line_range = b.u8()
        opcode_base = b.u8()
        b.bytes(opcode_base - 1)  # standard opcode lengths
        incdirs = [""]
        if version < 5:
            while True:
                s = b.cstr()
                if not s:
                    break
                incdirs.append(s)
            files = [""]  # 1-based
            while True:
                name = b.cstr()
                if not name:
                    break
                dir_idx = b.uleb()
                b.uleb(); b.uleb()  # mtime, length
                d = incdirs[dir_idx] if dir_idx < len(incdirs) else ""
                files.append(os.path.join(d, name).replace("\\", "/") if d else name)
        else:
            # DWARF5 directory/file entry formats — unlikely for 2015 MinGW
            def rd_entries():
                fmt_cnt = b.u8()
                fmts = [(b.uleb(), b.uleb()) for _ in range(fmt_cnt)]
                cnt = b.uleb()
                out = []
                for _ in range(cnt):
                    row = {}
                    for (c, f) in fmts:
                        row[c] = self.read_form(b, f, None, {"version": 5})
                    out.append(row)
                return out
            dirs = rd_entries()
            files = [""]
            for row in rd_entries():
                nm = row.get(0x03, ("str", "?"))[1]
                di = row.get(0x01, ("int", 0))[1]
                d = ""
                if 0 < di <= len(dirs):
                    d = dirs[di - 1].get(0x03, ("str", ""))[1]
                files.append(os.path.join(d, nm).replace("\\", "/") if d else nm)
        self.line_files[stmt_off] = files
        return files

    # ---------- .debug_info ----------
    def parse(self):
        b = Buf(self.debug_info)
        while b.p + 12 < len(self.debug_info):
            cu_off = b.p
            length = b.u32()
            if length == 0xFFFFFFFF:
                raise ValueError("DWARF64 not supported")
            if length == 0:
                break
            cu_end = b.p + length
            version = b.u16()
            if version >= 5:
                unit_type = b.u8()
                addr_size = b.u8()
                abbrev_off = b.u32()
            else:
                abbrev_off = b.u32()
                addr_size = b.u8()
            cu = {"off": cu_off, "version": version, "addr_size": addr_size,
                  "end": cu_end, "dies": []}
            abbrevs = self.parse_abbrevs(abbrev_off)
            self.parse_die_tree(b, cu, abbrevs, cu_off, cu_end)
            b.p = cu_end
            self.cus.append(cu)
        self.apply_origins()

    def parse_die_tree(self, b, cu, abbrevs, cu_off, cu_end):
        stack = []
        while b.p < cu_end:
            die_off = b.p
            code = b.uleb()
            if code == 0:
                if stack:
                    stack.pop()
                continue
            tag, has_children, attrs = abbrevs[code]
            die = {"tag": tag, "off": die_off, "cu": cu_off,
                   "parent": stack[-1]["off"] if stack else None, "attrs": {}}
            for (at, form, impl) in attrs:
                val = self.read_form(b, form, impl, cu)
                die["attrs"].setdefault(DW_AT.get(at, "at_0x%x" % at), val)
            cu["dies"].append(die)
            if has_children:
                stack.append(die)

    def apply_origins(self):
        """Resolve DW_AT_abstract_origin / DW_AT_specification: definition DIEs inherit
        name/type/decl info from their declaration DIE (GCC C output does this)."""
        alloff = {}
        for cu in self.cus:
            for die in cu["dies"]:
                alloff[die["off"]] = (cu, die)
        COPY = ("name", "type", "decl_file", "decl_line", "prototyped", "byte_size",
                "const_value", "external", "artificial", "encoding", "upper_bound",
                "count", "data_member_location", "inline", "linkage_name",
                "mips_linkage_name", "bit_size", "declaration")
        for _pass in range(2):  # origins can chain; two passes cover it
            for cu in self.cus:
                for die in cu["dies"]:
                    for key in ("abstract_origin", "specification"):
                        v = die["attrs"].get(key)
                        if not v:
                            continue
                        form, val = v
                        tgt = (cu["off"] + val) if form == "cu_ref" else val
                        hit = alloff.get(tgt)
                        if hit is None:
                            continue
                        origin = hit[1]
                        for k in COPY:
                            if k not in die["attrs"] and k in origin["attrs"]:
                                die["attrs"][k] = origin["attrs"][k]

    # ---------- helpers ----------
    @staticmethod
    def av(die, name, default=None):
        v = die["attrs"].get(name)
        return v[1] if v is not None else default


def decode_var_loc(addr_size, v):
    """DW_AT_location of a static object: DW_OP_addr (0x03) + address -> VA int.
    Returns None for anything else (loclist refs, register-relative, ...)."""
    if isinstance(v, (bytes, bytearray)) and len(v) == 1 + addr_size and v[0] == 0x03:
        return int.from_bytes(v[1:], "little")
    return None


def decode_member_loc(v):
    """DW_AT_data_member_location: DW_OP_plus_uconst expr -> int offset (else hex marker)."""
    if isinstance(v, bytes) and len(v) >= 2 and v[0] == 0x23:
        b = Buf(v)
        b.p = 1
        return b.uleb()
    if isinstance(v, bytes):
        return "expr:" + v.hex()
    return v


def norm_path(p, comp_dir):
    p = (p or "").replace("\\", "/")
    if p.startswith("/") or (len(p) > 2 and p[1] == ":"):
        return p
    return (comp_dir.rstrip("/") + "/" + p) if comp_dir else p


def main():
    pe_path, out_dir = sys.argv[1], sys.argv[2]
    pe = PE(pe_path)
    dw = Dwarf(pe)
    dw.parse()
    ib = pe.imagebase

    manifest = {"pe": pe_path, "imagebase": ib,
                "sections": {k: {"rawsize": v[1], "vsize": v[3]} for k, v in pe.sections.items()},
                "cu_count": len(dw.cus), "cus": []}
    types_dump = {"structs": [], "typedefs": [], "enums": [], "subprograms": [],
                  "base_types": [], "derived_types": [], "globals": []}

    total_funcs = 0
    for cu in dw.cus:
        dies = cu["dies"]
        root = dies[0] if dies else None
        cu_name = Dwarf.av(root, "name", "?") if root else "?"
        comp_dir = Dwarf.av(root, "comp_dir", "") if root else ""
        producer = Dwarf.av(root, "producer", "") if root else ""
        stmt = Dwarf.av(root, "stmt_list") if root else None
        lang = Dwarf.av(root, "language") if root else None
        low = Dwarf.av(root, "low_pc") if root else None
        high = Dwarf.av(root, "high_pc") if root else None
        files = dw.line_files.get(stmt) if stmt is not None else None
        if files is None and stmt is not None:
            try:
                files = dw.parse_line_header(stmt)
            except Exception as e:
                files = []
        entry = {"cu_name": cu_name, "comp_dir": comp_dir, "producer": producer,
                 "cu_off": cu["off"],
                 "language": DW_LANG.get(lang, lang), "stmt_list": stmt,
                 "low_pc": low, "high_pc": high,
                 "line_files": files or [],
                 "functions": [], "die_count": len(dies)}
        def decl_file_of(die):
            idx = Dwarf.av(die, "decl_file")
            if idx is None or not files or idx >= len(files):
                return None
            return files[idx]
        for die in dies:
            t = die["tag"]
            if t == "subprogram":
                name = Dwarf.av(die, "name")
                link = Dwarf.av(die, "linkage_name") or Dwarf.av(die, "mips_linkage_name")
                lo = Dwarf.av(die, "low_pc")
                hi = Dwarf.av(die, "high_pc")
                size = Dwarf.av(die, "byte_size")
                rngs = Dwarf.av(die, "ranges")
                params = []
                # formal params are separate DIEs; collect later by parent scan
                fn = {"name": name or link or "<anon>", "linkage": link,
                      "low_pc": lo, "high_pc": hi, "size": size, "ranges": rngs,
                      "decl_file": decl_file_of(die),
                      "decl_line": Dwarf.av(die, "decl_line"),
                      "inline": Dwarf.av(die, "inline"),
                      "declaration": Dwarf.av(die, "declaration"),
                      "die_off": die["off"]}
                entry["functions"].append(fn)
                # type dump
                types_dump["subprograms"].append({
                    "name": fn["name"], "low_pc": lo, "high_pc": hi,
                    "decl_file": fn["decl_file"], "decl_line": fn["decl_line"],
                    "type_ref": die["attrs"].get("type"),
                    "prototyped": Dwarf.av(die, "prototyped"),
                    "params": params, "cu": cu_name, "die_off": die["off"]})
                total_funcs += 1
            elif t == "formal_parameter":
                pass  # handled below in second pass
            elif t in ("structure_type", "union_type", "class_type"):
                types_dump["structs"].append({
                    "kind": t, "name": Dwarf.av(die, "name"),
                    "byte_size": Dwarf.av(die, "byte_size"),
                    "decl_file": decl_file_of(die), "decl_line": Dwarf.av(die, "decl_line"),
                    "members": [], "die_off": die["off"], "cu": cu_name})
            elif t == "typedef":
                types_dump["typedefs"].append({
                    "name": Dwarf.av(die, "name"),
                    "type_ref": die["attrs"].get("type"),
                    "decl_file": decl_file_of(die), "decl_line": Dwarf.av(die, "decl_line"),
                    "die_off": die["off"], "cu": cu_name})
            elif t == "enumeration_type":
                types_dump["enums"].append({
                    "name": Dwarf.av(die, "name"),
                    "byte_size": Dwarf.av(die, "byte_size"),
                    "decl_file": decl_file_of(die), "decl_line": Dwarf.av(die, "decl_line"),
                    "values": [], "die_off": die["off"], "cu": cu_name})
            elif t == "base_type":
                types_dump["base_types"].append({
                    "name": Dwarf.av(die, "name"),
                    "byte_size": Dwarf.av(die, "byte_size"),
                    "encoding": Dwarf.av(die, "encoding"),
                    "die_off": die["off"]})
            elif t in ("pointer_type", "reference_type", "rvalue_reference_type",
                       "const_type", "volatile_type", "restrict_type", "packed_type",
                       "array_type", "subroutine_type", "ptr_to_member_type"):
                types_dump["derived_types"].append({
                    "kind": t, "type_ref": die["attrs"].get("type"),
                    "byte_size": Dwarf.av(die, "byte_size"),
                    "decl_file": decl_file_of(die), "decl_line": Dwarf.av(die, "decl_line"),
                    "die_off": die["off"], "cu": cu_name, "params": []})
            elif t == "subrange_type":
                types_dump["derived_types"].append({
                    "kind": t, "type_ref": die["attrs"].get("type"),
                    "upper_bound": Dwarf.av(die, "upper_bound"),
                    "count": Dwarf.av(die, "count"),
                    "die_off": die["off"], "parent": die.get("parent"), "cu": cu_name})
            elif t == "variable":
                # DW_TAG_variable: file-scope object or block-scope static.  A
                # DW_OP_addr expression locates it in .text/.data/.rdata/.bss;
                # decode it so table contents can be recovered from the PE
                # image bytes at that VA (see scripts/dwarf_tables.py).
                loc = Dwarf.av(die, "location")
                addr = decode_var_loc(cu.get("addr_size", 4), loc)
                types_dump["globals"].append({
                    "name": Dwarf.av(die, "name") or Dwarf.av(die, "linkage_name"),
                    "type_ref": die["attrs"].get("type"),
                    "location_raw": loc.hex() if isinstance(loc, (bytes, bytearray)) else loc,
                    "addr": addr,
                    "decl_file": decl_file_of(die), "decl_line": Dwarf.av(die, "decl_line"),
                    "external": Dwarf.av(die, "external"),
                    "die_off": die["off"], "parent": die.get("parent"), "cu": cu_name})
        # second pass: attach members / enumerators / params via true parent links
        struct_by_off = {s["die_off"]: s for s in types_dump["structs"]}
        enum_by_off = {e["die_off"]: e for e in types_dump["enums"]}
        sub_by_off = {s["die_off"]: s for s in types_dump["subprograms"]}
        der_by_off = {d["die_off"]: d for d in types_dump["derived_types"] if d.get("params") is not None}
        for die in dies:
            par = die.get("parent")
            if die["tag"] == "member" and par in struct_by_off:
                struct_by_off[par]["members"].append({
                    "name": Dwarf.av(die, "name"),
                    "type_ref": die["attrs"].get("type"),
                    "bit_size": Dwarf.av(die, "bit_size"),
                    "data_member_location": decode_member_loc(Dwarf.av(die, "data_member_location"))})
            elif die["tag"] == "enumerator" and par in enum_by_off:
                enum_by_off[par]["values"].append({
                    "name": Dwarf.av(die, "name"),
                    "value": Dwarf.av(die, "const_value")})
            elif die["tag"] == "formal_parameter":
                owner = sub_by_off.get(par) or der_by_off.get(par)
                if owner is not None:
                    owner["params"].append({
                        "name": Dwarf.av(die, "name"),
                        "type_ref": die["attrs"].get("type"),
                        "artificial": Dwarf.av(die, "artificial")})
            elif die["tag"] == "unspecified_parameters":
                owner = sub_by_off.get(par) or der_by_off.get(par)
                if owner is not None:
                    owner["params"].append({"name": "...", "type_ref": None})
        manifest["cus"].append(entry)

    manifest["total_functions"] = total_funcs
    os.makedirs(out_dir, exist_ok=True)
    with open(os.path.join(out_dir, "cu_manifest.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, indent=1)
    with open(os.path.join(out_dir, "dwarf_types.json"), "w", encoding="utf-8") as f:
        json.dump(types_dump, f, indent=1)
    with open(os.path.join(out_dir, "dwarf_globals.json"), "w", encoding="utf-8") as f:
        json.dump(types_dump["globals"], f, indent=1)
    print("CUs: %d  functions: %d" % (len(dw.cus), total_funcs))
    print("structs: %d  typedefs: %d  enums: %d  base: %d" % (
        len(types_dump["structs"]), len(types_dump["typedefs"]),
        len(types_dump["enums"]), len(types_dump["base_types"])))


if __name__ == "__main__":
    main()
