#!/usr/bin/env python3
"""Function-level comparison of two PowerPC (or, with --arch arm, ARM) ELF *executables*
(original vs rebuilt).

Executables have no relocations left, so this works from the disassembly
(cross objdump -d -C) instead of relocations (cf. tools/elfcmp.py for the .ko files).

For every function of the original it collects
  calls    targets of bl, and of b to the start of another function (tail calls), as a
           multiset of names: PLT imports by symbol name (a @plt stub or a JMP_SLOT slot),
           internal functions by name
  strings  NUL-terminated .rodata strings whose address is built by lis/addi (or lis/ori,
           lis + d(rX) loads) inside the function, as a set
and compares them with the rebuilt function of the same name.

Original function names: the .symtab when present (C++ names demangled); otherwise the
reconstruction's address comments: every comment in --src files that holds an address
0x1xxxxxxx names the function defined right after it (within 6 lines). A comment may
carry several tagged addresses ("dec 0x10001fbc, enc 0x10001554"); --tag selects the
tag, an untagged address is used when the tag is absent. Function boundaries of a
stripped original come from an IDA export json (--ida-json, tools ida_export_pe.py).

Normalisation (reported, not hidden): glibc 2.6's -mlong-double-64 __nldbl_X imports
compare as X; printf/puts/putchar, fprintf/fputs/fputc/fwrite and sprintf/strcpy are
the same "printf-family" call when one side is the other's gcc builtin folding; strings
compare without a trailing newline (printf("x\\n") -> puts("x")). The PowerPC
out-of-line register save/restore helpers (_savegpr_N, _restgpr_N, ...) and libgcc
helpers that only one compiler emits are ignored (listed in IGNORE).

ARM mode (--arch arm; everything above is unchanged for the default --arch ppc):
little-endian ELF, R_ARM_JUMP_SLOT PLT slots; calls are bl/blx/bl<cond> and b/b<cond> to a
function start; string addresses come from pc-relative literal-pool loads
("ldr rX, [pc, #n]  @ addr"), and the pool words themselves are not decoded as code.
Address comments in the sources are ranges "0x<start>..0x<end>" (any number of hex digits).
--names-json takes a gendraft index.json (address -> reconstruction name, class); with
--scope twc only the functions classified TWC there are compared. A function the sources
mark "NOT YET COMPILED: <name>" is reported as NOTCOMPILED (a rebuilt symbol of that name
is a link stub). libgcc division/EABI helpers are ignored (ARM_IGNORE).

usage: exec_callcmp.py --orig ELF --rebuilt ELF [--src DIR ...] [--tag T]
                       [--ida-json J] [--objdump CMD] [--md OUT] [--json OUT] [--title T]
                       [--only NAME ...] [--arch ppc|arm] [--names-json J] [--scope twc]
"""
import argparse
import collections
import json
import os
import re
import struct
import subprocess
import sys

IGNORE_RE = re.compile(r"^(_savegpr|_restgpr|_savefpr|_restfpr|_save32gpr|_rest32gpr)_\d+(_x)?$|"
                       r"^(___swab32|__fswab32|__swab32|___swab16|__fswab16|__swab16|___arch__swab32|"
                       r"__stack_chk_fail|__stack_chk_fail_local|__gmon_start__|"
                       r"__divdi3|__udivdi3|__moddi3|__umoddi3|__ashldi3|__ashrdi3|__lshrdi3|"
                       r"__floatdidf|__floatundidf|__fixdfdi|__fixunsdfdi|__cmpdi2|__ucmpdi2|"
                       r"__floatdisf|__floatundisf|__fixsfdi|__fixunssfdi|"
                       # ELDK ppc_4xx is soft-float: libgcc FP emulation calls (rebuilt: hard FP)
                       r"__(add|sub|mul|div|neg)[sd]f3|__float(un)?si[sd]f|__fixuns[sd]fsi|__fix[sd]fsi|"
                       r"__extendsfdf2|__truncdfsf2|__(eq|ne|lt|le|gt|ge|un)[sd]f2)$")
FAMILY = {"printf": "printf*", "puts": "printf*", "putchar": "printf*", "vprintf": "printf*",
          "fprintf": "fprintf*", "fputs": "fprintf*", "fputc": "fprintf*", "fwrite": "fprintf*",
          "putc": "fprintf*", "_IO_putc": "fprintf*", "vfprintf": "fprintf*"}
ALIAS = {"__isoc99_sscanf": "sscanf", "__isoc99_fscanf": "fscanf", "__isoc99_scanf": "scanf",
         "__isoc23_sscanf": "sscanf", "__isoc23_strtol": "strtol", "__isoc23_strtoul": "strtoul",
         "__isoc23_strtoll": "strtoll", "__isoc23_strtoull": "strtoull", "__isoc23_fscanf": "fscanf",
         "_IO_getc": "getc", "_IO_putc": "putc", "__strtol_internal": "strtol",
         "__strtoul_internal": "strtoul", "__strtoll_internal": "strtoll",
         "__strtoull_internal": "strtoull", "__xstat": "stat", "__fxstat": "fstat",
         "__xstat64": "stat64", "__fxstat64": "fstat64", "__lxstat": "lstat",
         "__errno_location": "errno", "__ctype_b_loc": "ctype",
         # glibc 2.41 on 32-bit: 64-bit time_t and large-file entry points (-D_TIME_BITS=64
         # is not used, but glibc's headers still redirect these)
         "__clock_gettime64": "clock_gettime", "__ioctl_time64": "ioctl", "__fcntl_time64": "fcntl",
         "__setsockopt64": "setsockopt", "__getsockopt64": "getsockopt", "__select64": "select",
         "__nanosleep64": "nanosleep", "__sem_timedwait64": "sem_timedwait",
         "__pthread_cond_timedwait64": "pthread_cond_timedwait", "__time64": "time",
         "__gettimeofday64": "gettimeofday", "__localtime64": "localtime", "__mktime64": "mktime",
         "__localtime64_r": "localtime_r", "__gmtime64": "gmtime", "__gmtime64_r": "gmtime_r",
         "__ctime64": "ctime", "__difftime64": "difftime", "__stat64_time64": "stat",
         "__fstat64_time64": "fstat", "__lstat64_time64": "lstat", "__recvmsg64": "recvmsg",
         "__sendmsg64": "sendmsg", "__utime64": "utime", "__settimeofday64": "settimeofday",
         "open64": "open", "mmap64": "mmap", "fopen64": "fopen", "lseek64": "lseek",
         "ftruncate64": "ftruncate", "fseeko64": "fseeko", "ftello64": "ftello",
         "stat64": "stat", "fstat64": "fstat", "lstat64": "lstat", "creat64": "creat",
         "readdir64": "readdir", "pread64": "pread", "pwrite64": "pwrite",
         # glibc 2.6's atoi is an inline strtol in <stdlib.h> only when optimizing
         "atoi": "strtol", "atol": "strtol",
         # gcc 14 folds malloc + memset(0) into calloc
         "calloc": "malloc"}
# calls that one compiler expands inline (gcc 14 -O2 inlines small memset/memcpy and
# htons/htonl; gcc 4.2 -O0 calls them, and its out-of-line <asm/byteorder.h> copies)
BUILTIN_RE = re.compile(r"^(memset|memcpy|htons|htonl|ntohs|ntohl|__fswab64|___swab64|__swab64)$")
# ARM: libgcc / EABI run-time helpers (MontaVista GCC 3.4 and gcc 14 pick different ones)
ARM_IGNORE_RE = re.compile(r"^(__aeabi_\w+|__(u)?(div|mod)(si|di)3|__udivmoddi4|__divmoddi4|"
                           r"__gnu_\w+|__(ash|lsh)(l|r)di3|__muldi3|__clzsi2|__ctzsi2|__popcountsi2|"
                           r"__(add|sub|mul|div|neg)[sd]f3|__float(un)?(si|di)[sd]f|__fix(uns)?[sd]f(si|di)|"
                           r"__extendsfdf2|__truncdfsf2|__(eq|ne|lt|le|gt|ge|un)[sd]f2|__cmpdi2|__ucmpdi2|"
                           r"__sync_\w+|__kernel_\w+|abort)$")
ARCH = "ppc"
ARM_COND = {"eq", "ne", "cs", "cc", "hs", "lo", "mi", "pl", "vs", "vc", "hi", "ls", "ge", "lt", "gt", "le", "al"}


def arm_is_call(mn):
    return mn in ("bl", "blx") or (len(mn) == 4 and mn[:2] == "bl" and mn[2:] in ARM_COND) or \
        (len(mn) == 5 and mn[:3] == "blx" and mn[3:] in ARM_COND)


def arm_is_branch(mn):
    return mn == "b" or (len(mn) == 3 and mn[0] == "b" and mn[1:] in ARM_COND)


def ignored(n):
    return bool(IGNORE_RE.match(n)) or (ARCH == "arm" and bool(ARM_IGNORE_RE.match(n)))


ARM_ALIAS = {"__setitimer64": "setitimer", "__getitimer64": "getitimer", "__utimes64": "utimes",
             "__futimes64": "futimes", "__wait4_time64": "wait4"}


def norm_callee(n):
    n = re.sub(r"@.*$", "", n)
    if ARCH == "arm":
        n = ARM_ALIAS.get(n, n)
    n = re.sub(r"\(.*$", "", n)  # demangled C++ signature
    if n.startswith("__nldbl_"):
        n = n[len("__nldbl_"):]
    n = ALIAS.get(n, n)
    if BUILTIN_RE.match(n):
        return None
    return n


class Elf:
    """Minimal ELF32 section/symbol reader (stdlib only; big-endian PPC, little-endian ARM)."""

    def __init__(self, path):
        self.data = open(path, "rb").read()
        d = self.data
        assert d[:4] == b"\x7fELF" and d[4] == 1 and d[5] in (1, 2), path
        self.e = ">" if d[5] == 2 else "<"
        e = self.e
        (self.shoff,) = struct.unpack_from(e + "I", d, 0x20)
        self.shentsize, self.shnum, self.shstrndx = struct.unpack_from(e + "HHH", d, 0x2E)
        self.secs = []
        for i in range(self.shnum):
            v = struct.unpack_from(e + "IIIIIIIIII", d, self.shoff + i * self.shentsize)
            self.secs.append(dict(name_off=v[0], type=v[1], flags=v[2], addr=v[3], off=v[4],
                                  size=v[5], link=v[6], info=v[7], entsize=v[9]))
        sh = self.secs[self.shstrndx]
        for s in self.secs:
            s["name"] = self._cstr(sh["off"] + s["name_off"])

    def _cstr(self, off):
        e = self.data.index(b"\0", off)
        return self.data[off:e].decode("latin1")

    def sec(self, name):
        for s in self.secs:
            if s["name"] == name:
                return s
        return None

    def jmp_slots(self):
        """old-style (BSS) PLT: slot address -> symbol name, from .rela.plt + .dynsym."""
        out = {}
        if self.e == "<":   # ARM: .rel.plt, R_ARM_JUMP_SLOT
            rp = self.sec(".rel.plt")
            ds = self.sec(".dynsym")
            if not rp or not ds:
                return out
            dstr = self.secs[ds["link"]]
            for i in range(rp["size"] // 8):
                r_off, r_info = struct.unpack_from("<II", self.data, rp["off"] + 8 * i)
                if r_info & 0xFF != 22:
                    continue
                st_name = struct.unpack_from("<I", self.data, ds["off"] + 16 * (r_info >> 8))[0]
                out[r_off] = self._cstr(dstr["off"] + st_name)
            return out
        rp = self.sec(".rela.plt")
        ds = self.sec(".dynsym")
        if not rp or not ds:
            return out
        dstr = self.secs[ds["link"]]
        for i in range(rp["size"] // 12):
            r_off, r_info, _ = struct.unpack_from(">IIi", self.data, rp["off"] + 12 * i)
            if r_info & 0xFF != 21:  # R_PPC_JMP_SLOT
                continue
            st_name = struct.unpack_from(">I", self.data, ds["off"] + 16 * (r_info >> 8))[0]
            out[r_off] = self._cstr(dstr["off"] + st_name)
        return out

    def string_at(self, addr):
        for s in self.secs:
            if s["type"] == 1 and s["addr"] <= addr < s["addr"] + s["size"] and not (s["flags"] & 4) \
                    and s["name"].startswith((".rodata", ".data")):
                off = s["off"] + addr - s["addr"]
                end = self.data.find(b"\0", off, s["off"] + s["size"])
                if end <= off:
                    return None
                raw = self.data[off:end]
                if all(32 <= c < 127 or c in (9, 10, 13) for c in raw):
                    return raw.decode("latin1")
                return None
        return None

    def in_text(self, addr):
        t = self.sec(".text")
        return t is not None and t["addr"] <= addr < t["addr"] + t["size"]

    def word_at(self, addr):
        for s in self.secs:
            if s["type"] == 1 and s["addr"] <= addr <= s["addr"] + s["size"] - 4 and not (s["flags"] & 4) \
                    and s["name"].startswith((".rodata", ".data", ".sdata", ".got")) and not (addr & 3):
                return struct.unpack_from(self.e + "I", self.data, s["off"] + addr - s["addr"])[0]
        return None

    def in_exec(self, addr):
        return any(s["flags"] & 4 and s["addr"] <= addr < s["addr"] + s["size"] for s in self.secs)

    def text_word(self, addr):
        """ARM literal-pool word inside an executable section."""
        for s in self.secs:
            if s["type"] == 1 and (s["flags"] & 4) and s["addr"] <= addr <= s["addr"] + s["size"] - 4 \
                    and not (addr & 3):
                return struct.unpack_from(self.e + "I", self.data, s["off"] + addr - s["addr"])[0]
        return None

    def strings_via_block(self, addr, words=8):
        """strings pointed to by a small constant block (a -O0 aggregate initializer copied
        from .rodata, e.g. TWCTraceCallback_t callbacks[] = {{fxn, "name", "usage"}})."""
        out = []
        for s in self.secs:
            if s["type"] == 1 and s["addr"] <= addr < s["addr"] + s["size"] and not (s["flags"] & 4) \
                    and s["name"].startswith(".rodata") and not (addr & 3):
                for i in range(words):
                    a = addr + 4 * i
                    if a + 4 > s["addr"] + s["size"]:
                        break
                    (w,) = struct.unpack_from(self.e + "I", self.data, s["off"] + a - s["addr"])
                    t = self.string_at(w) if w != addr else None
                    if t:
                        out.append(t)
                    elif not self.in_text(w):
                        break   # the block is pointers only (strings, functions)
        return out


LABEL = re.compile(r"^([0-9a-f]{8}) <(.+)>:$")
INSN = re.compile(r"^\s*([0-9a-f]+):\s+(\S+)\s*(.*)$")


def disassemble(objdump, path):
    out = subprocess.run([objdump, "-d", "-C", "--no-show-raw-insn", "-j", ".text", path],
                         capture_output=True, text=True, check=True).stdout
    labels, insns = [], []
    for line in out.splitlines():
        m = LABEL.match(line)
        if m:
            labels.append((int(m.group(1), 16), m.group(2)))
            continue
        m = INSN.match(line)
        if m:
            insns.append((int(m.group(1), 16), m.group(2), m.group(3)))
    # PLT stubs outside .text (secure-plt / BSS plt) are named by objdump in the operand
    return labels, insns


def scan_src_names_arm(dirs):
    """ARM: address -> name from range comments "0x<start>..0x<end>"; the definition must
    follow before the next range comment (draft headers of bodiless functions are skipped)."""
    rng = re.compile(r"0x([0-9a-fA-F]{3,8})\.\.0x[0-9a-fA-F]{3,8}")
    def_re = re.compile(r"^(?!\s)(?!typedef|struct\s+\w+\s*\{|static\s+const|extern|#)"
                        r"[\w\s\*]*?\b([A-Za-z_]\w*)\s*\([^;]*$")
    names = {}
    for d in dirs:
        for root, _, files in os.walk(d):
            for fn in files:
                if not fn.endswith((".c", ".cpp", ".h")):
                    continue
                lines = open(os.path.join(root, fn), encoding="utf-8", errors="replace").read().splitlines()
                for i, ln in enumerate(lines):
                    m = rng.search(ln)
                    if not m or ("/*" not in ln and "//" not in ln and not ln.lstrip().startswith("*")):
                        continue
                    for j in range(i + 1, min(i + 12, len(lines))):
                        if rng.search(lines[j]):
                            break
                        dm = def_re.match(lines[j])
                        if dm and dm.group(1) not in ("if", "while", "for", "switch", "return", "sizeof"):
                            names.setdefault(int(m.group(1), 16), dm.group(1))
                            break
    return names


def scan_notcompiled(dirs):
    out = set()
    for d in dirs:
        for root, _, files in os.walk(d):
            for fn in files:
                if fn.endswith((".c", ".cpp", ".h")):
                    t = open(os.path.join(root, fn), encoding="utf-8", errors="replace").read()
                    out.update(re.findall(r"NOT YET COMPILED: ([A-Za-z_]\w*)", t))
    return out


def scan_src_names(dirs, tag):
    """address -> function name from comments in the reconstruction sources."""
    if ARCH == "arm":
        return scan_src_names_arm(dirs)
    addr_re = re.compile(r"(?:\b([A-Za-z_][\w]*)[\s:=]+)?0x(1[0-9a-fA-F]{7})\b")
    def_re = re.compile(r"^(?!\s)(?!typedef|struct\s+\w+\s*\{|static\s+const|extern|#)"
                        r"[\w\s\*]*?\b([A-Za-z_]\w*)\s*\([^;]*$")
    names = {}
    for d in dirs:
        for root, _, files in os.walk(d):
            for fn in files:
                if not fn.endswith((".c", ".cpp", ".h")):
                    continue
                lines = open(os.path.join(root, fn), encoding="utf-8", errors="replace").read().splitlines()
                for i, ln in enumerate(lines):
                    if "/*" not in ln and "//" not in ln:
                        continue
                    hits = addr_re.findall(ln)
                    if not hits:
                        continue
                    chosen = None
                    if tag:
                        for t, a in hits:
                            if t == tag:
                                chosen = a
                    if chosen is None:
                        untagged = [a for t, a in hits if not t or t in ("line", "at", "pc")]
                        if len(untagged) == 1 or (untagged and not tag):
                            chosen = untagged[0]
                    if chosen is None:
                        continue
                    for j in range(i + 1, min(i + 7, len(lines))):
                        m = def_re.match(lines[j])
                        if m and m.group(1) not in ("if", "while", "for", "switch", "return", "sizeof"):
                            names.setdefault(int(chosen, 16), m.group(1))
                            break
    return names


class Image:
    def __init__(self, path, objdump, funcs_json=None, srcnames=None):
        self.path = path
        self.elf = Elf(path)
        self.slots = self.elf.jmp_slots()
        labels, self.insns = disassemble(objdump, path)
        text = self.elf.sec(".text")
        self.text_lo, self.text_hi = text["addr"], text["addr"] + text["size"]
        starts = {}
        if funcs_json:
            fj = json.load(open(funcs_json))
            for f in (fj["functions"] if isinstance(fj, dict) else fj):
                if self.text_lo <= f["start"] < self.text_hi and not f.get("thunk"):
                    starts[f["start"]] = f["name"]
        for a, n in labels:
            if self.text_lo <= a < self.text_hi and not n.startswith(".text") and "+0x" not in n:
                starts[a] = re.sub(r"\(.*\)$", "", n) if "(" in n else n
        for a, n in (srcnames or {}).items():
            if a in starts and (starts[a].startswith(("sub_", ".")) or a not in dict(labels)):
                starts[a] = n
        self.starts = dict(sorted(starts.items()))
        addrs = list(self.starts)
        self.funcs = {}
        for i, a in enumerate(addrs):
            end = addrs[i + 1] if i + 1 < len(addrs) else self.text_hi
            self.funcs[a] = (self.starts[a], end)
        self.byname = {}  # name -> addresses (static functions may repeat across CUs)
        for a, (n, e) in self.funcs.items():
            self.byname.setdefault(n, []).append(a)

    def func_of(self, addr):
        best = None
        for a in self.starts:
            if a <= addr:
                best = a
            else:
                break
        return best

    def analyse_arm(self, start):
        name, end = self.funcs[start]
        calls, strings = collections.Counter(), set()
        body = [(a, mn, ops) for a, mn, ops in self.insns if start <= a < end]
        pool = set()
        lit = re.compile(r"\[pc, #(-?\d+)\]\s*(?:[@;]\s*(?:0x)?([0-9a-f]+))?")
        for addr, mn, ops in body:
            if mn.startswith("ldr") and "[pc" in ops:
                m = lit.search(ops)
                if m:
                    pool.add(m.group(2) and int(m.group(2), 16) or (addr + 8 + int(m.group(1))))
        for addr, mn, ops in body:
            if addr in pool or mn.startswith("."):
                continue
            if arm_is_call(mn) or arm_is_branch(mn):
                m = re.match(r"([0-9a-f]+)(?:\s+<([^>]+)>)?", ops)
                if not m:
                    continue
                tgt = int(m.group(1), 16)
                sym = m.group(2) or ""
                call = arm_is_call(mn)
                callee = None
                if re.match(r"^[\w.]+@plt$", sym):   # not "<x@plt+0x..>": stripped .text after the PLT
                    callee = sym.split("@plt")[0]
                elif tgt in self.slots:
                    callee = self.slots[tgt]
                elif self.text_lo <= tgt < self.text_hi:
                    f = self.func_of(tgt)
                    if f is not None and (call or (tgt == f and f != start)):
                        callee = self.funcs[f][0]
                elif call and self.elf.in_exec(tgt):
                    callee = sym.split("+")[0] if sym else f"0x{tgt:x}"
                # (a call outside every executable section is a data word decoded as code)
                if callee:
                    callee = norm_callee(callee)
                    if callee and not ignored(callee):
                        calls[callee] += 1
                continue
            if mn.startswith("ldr") and "[pc" in ops:
                m = lit.search(ops)
                if not m:
                    continue
                pa = m.group(2) and int(m.group(2), 16) or (addr + 8 + int(m.group(1)))
                w = self.elf.text_word(pa)
                if w is None:
                    continue
                s = self.elf.string_at(w)
                if s:
                    strings.add(s)
                elif s is None:
                    strings.update(self.elf.strings_via_block(w))
        return calls, strings

    def analyse(self, start):
        if ARCH == "arm":
            return self.analyse_arm(start)
        name, end = self.funcs[start]
        calls, strings = collections.Counter(), set()
        hi = {}
        for addr, mn, ops in self.insns:
            if addr < start or addr >= end:
                continue
            if mn in ("bl", "b") and ops:
                m = re.match(r"([0-9a-f]+)(?:\s+<([^>]+)>)?", ops)
                if not m:
                    continue
                tgt = int(m.group(1), 16)
                sym = m.group(2) or ""
                callee = None
                if "@plt" in sym:
                    callee = sym.split("@plt")[0]
                elif tgt in self.slots:
                    callee = self.slots[tgt]
                elif self.text_lo <= tgt < self.text_hi:
                    f = self.func_of(tgt)
                    if f is not None and (mn == "bl" or (tgt == f and f != start)):
                        callee = self.funcs[f][0]
                elif mn == "bl":
                    callee = sym.split("+")[0] if sym else f"0x{tgt:x}"
                if callee:
                    callee = norm_callee(callee)
                    if callee and not ignored(callee):
                        calls[callee] += 1
                continue
            m = re.match(r"(r\d+),(-?\d+|0x[0-9a-f]+)$", ops) if mn == "lis" else None
            if m:
                hi[m.group(1)] = (int(m.group(2), 0) & 0xFFFF) << 16
                continue
            if mn in ("addi", "ori", "la"):
                m = re.match(r"(r\d+),(r\d+),(-?\d+|0x[0-9a-f]+)$", ops)
                if m and m.group(2) in hi:
                    v = int(m.group(3), 0)
                    a = (hi[m.group(2)] + (v if mn != "ori" else v & 0xFFFF)) & 0xFFFFFFFF
                    s = self.elf.string_at(a)
                    if s is not None and s != "":
                        strings.add(s)
                    elif s is None:
                        strings.update(self.elf.strings_via_block(a))
                    if mn != "ori" and m.group(1) != m.group(2):
                        pass
                    continue
            m = re.match(r"(r\d+),(-?\d+)\((r\d+)\)$", ops)
            if m and m.group(3) in hi and mn.startswith(("lwz", "lbz", "lhz", "stw")):
                if mn == "lwz":
                    # gcc 4.2 -O2 address tables: lis rX,hi; lwz rY,lo(rX) loads a string pointer
                    a = (hi[m.group(3)] + int(m.group(2))) & 0xFFFFFFFF
                    w = self.elf.word_at(a)
                    t = self.elf.string_at(w) if w is not None else None
                    if t:
                        strings.add(t)
                continue
        return calls, strings


def family(c):
    out = collections.Counter()
    for k, v in c.items():
        out[FAMILY.get(k, k)] += v
    return out


def sstrip(ss):
    # printf("\n") -> putchar('\n') leaves no string: drop what is empty after the strip
    return {s.rstrip("\n") for s in ss} - {""}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--orig", required=True)
    ap.add_argument("--rebuilt", required=True)
    ap.add_argument("--src", nargs="*", default=[])
    ap.add_argument("--tag")
    ap.add_argument("--ida-json")
    ap.add_argument("--objdump", default="powerpc-linux-gnu-objdump")
    ap.add_argument("--md")
    ap.add_argument("--json")
    ap.add_argument("--title")
    ap.add_argument("--only", nargs="*")
    ap.add_argument("--arch", choices=("ppc", "arm"), default="ppc")
    ap.add_argument("--names-json", help="ARM: gendraft index.json (address -> name, class)")
    ap.add_argument("--scope", help="ARM: only functions of this index.json class (e.g. twc)")
    a = ap.parse_args()
    global ARCH
    ARCH = a.arch
    if ARCH == "arm" and a.objdump == "powerpc-linux-gnu-objdump":
        a.objdump = "arm-linux-gnueabi-objdump"

    srcnames = scan_src_names(a.src, a.tag)
    scope = None
    notcompiled = scan_notcompiled(a.src) if ARCH == "arm" else set()
    if a.names_json:
        for f in json.load(open(a.names_json)):
            if not f["name"].startswith("sub_"):
                srcnames.setdefault(f["start"], f["name"])
        if a.scope:
            scope = {f["start"] for f in json.load(open(a.names_json)) if f["class"] == a.scope}
    o = Image(a.orig, a.objdump, a.ida_json, srcnames)
    r = Image(a.rebuilt, a.objdump)
    if ARCH == "arm" and a.names_json:
        # code after an index function's end that IDA never made a function of (no draft body):
        # give it its own row (NODRAFT) instead of folding it into the preceding function
        for f in json.load(open(a.names_json)):
            st, en = f["start"], f.get("end")
            if st not in o.funcs or not en:
                continue
            name, oend = o.funcs[st]
            if en < oend and any(en <= x < oend and (mn.startswith(("push", "stmdb", "stmfd")) or
                                                    (mn == "mov" and ops.replace(" ", "") == "ip,sp"))
                                 for x, mn, ops in o.insns):   # a function prologue in the gap
                o.funcs[st] = (name, en)
                o.funcs[en] = (f"nodraft_{en:x}", oend)
                o.starts[en] = f"nodraft_{en:x}"
                if scope is not None and st in scope:
                    scope.add(en)
        o.starts = dict(sorted(o.starts.items()))
        o.funcs = dict(sorted(o.funcs.items()))

    crt = {"_init", "_start", "__do_global_dtors_aux", "call___do_global_dtors_aux", "frame_dummy",
           "call_frame_dummy", "__libc_csu_fini", "__libc_csu_init", "__do_global_ctors_aux",
           "call___do_global_ctors_aux", "_fini", "start", ".init_proc", ".term_proc",
           "deregister_tm_clones", "register_tm_clones", "_dl_relocate_static_pie"}
    rows = []
    seen = collections.Counter()
    for start, (name, end) in o.funcs.items():
        if name in crt or ignored(name) or BUILTIN_RE.match(name) or name.startswith("."):
            continue
        if scope is not None and start not in scope:
            continue
        if a.only and name not in a.only:
            continue
        oc, os_ = o.analyse(start)
        row = {"name": name, "orig": f"0x{start:08x}", "size": end - start}
        k = seen[name]
        seen[name] += 1
        if name.startswith("nodraft_"):   # ARM: no IDA function, so no draft body
            row.update(status="NODRAFT", orig_calls=dict(oc))
            rows.append(row)
            continue
        if name in notcompiled:   # ARM: the sources mark it; any rebuilt symbol is a link stub
            row.update(status="NOTCOMPILED", orig_calls=dict(oc))
            rows.append(row)
            continue
        if len(r.byname.get(name, [])) <= k:
            row.update(status="MISSING", orig_calls=dict(oc))
            rows.append(row)
            continue
        raddr = r.byname[name][k]
        rc, rs = r.analyse(raddr)
        same_calls = oc == rc
        fam_calls = family(oc) == family(rc)
        same_str = sstrip(os_) == sstrip(rs)
        if same_calls and same_str:
            st = "OK"
        elif fam_calls and same_str:
            st = "OK~"  # equal modulo printf-family folding
        elif set(family(oc)) == set(family(rc)) and same_str:
            st = "OK#"  # same callees and strings, different call counts (-O0 vs -O2 paths)
        elif fam_calls or same_calls:
            st = "STR"
        else:
            st = "DIFF"
        row.update(status=st, rebuilt=f"0x{raddr:08x}", ncalls=sum(oc.values()),
                   nstrings=len(os_))
        if st != "OK":
            fo, fr = family(oc), family(rc)
            row["calls_only_orig"] = dict(fo - fr)
            row["calls_only_rebuilt"] = dict(fr - fo)
            row["strings_only_orig"] = sorted(sstrip(os_) - sstrip(rs))
            row["strings_only_rebuilt"] = sorted(sstrip(rs) - sstrip(os_))
        rows.append(row)
    extra = sorted(n for n in r.byname if n not in {x["name"] for x in rows} and n not in crt
                   and not ignored(n) and not n.startswith((".", "_GLOBAL_", "__")))
    cnt = collections.Counter(x["status"] for x in rows)
    summary = {"orig": os.path.basename(a.orig), "rebuilt": os.path.basename(a.rebuilt),
               "functions": len(rows), "status": dict(cnt), "extra_in_rebuilt": extra}
    if a.json:
        json.dump({"summary": summary, "rows": rows}, open(a.json, "w"), indent=1)
    lines = []
    if a.md:
        t = a.title or summary["orig"]
        lines.append(f"### {t}\n")
        lines.append(f"{len(rows)} functions: " + ", ".join(f"{k} {v}" for k, v in sorted(cnt.items())) +
                     (f"; only in rebuilt: {', '.join(extra)}" if extra else "") + "\n")
        lines.append("| function | orig | rebuilt | calls | strings | status | differences |")
        lines.append("|---|---|---|---|---|---|---|")
        for x in rows:
            d = []
            for k, lab in (("calls_only_orig", "-"), ("calls_only_rebuilt", "+")):
                if x.get(k):
                    d.append(lab + "calls " + ", ".join(f"{n}x{c}" if c > 1 else n for n, c in sorted(x[k].items())))
            for k, lab in (("strings_only_orig", "-"), ("strings_only_rebuilt", "+")):
                if x.get(k):
                    d.append(lab + "str " + "; ".join(repr(s)[:60] for s in x[k]))
            lines.append(f"| `{x['name']}` | {x['orig']} | {x.get('rebuilt', '-')} | {x.get('ncalls', '')} | "
                         f"{x.get('nstrings', '')} | {x['status']} | {' / '.join(d).replace('|', '¦')} |")
        open(a.md, "w", encoding="utf-8").write("\n".join(lines) + "\n")
    print(json.dumps(summary))


if __name__ == "__main__":
    main()
