#!/usr/bin/env python3
"""Turn the gendraft Hex-Rays drafts of a DaVinci ARM program into a compilable build and
generate what the drafts do not contain.

  hr2c.py convert FILE...          in place, idempotent: drop the Hex-Rays named call
                                   arguments ("f(a1: x)" -> "f(x)"; string/char literals are
                                   left alone) and include hexrays_compat.h + twc_gen.h
  hr2c.py gen PROG                 write <progdir>/gen/twc_gen.h (prototypes of every program
                                   function from the Hex-Rays export, under the
                                   reconstruction's names; extern declarations of the
                                   global data the bodies use) and <progdir>/gen/stubs.c
                                   (third-party functions: INFERRED stubs; data definitions)
  hr2c.py build PROG [O]           gen + compile + link into O (default
                                   $HOME/os2-stage/hdcards/davinci-arm)
  hr2c.py verify PROG [O]          build + tools/exec_callcmp.py --arch arm

Program table: PROGS below.  Library modules (src/davinci/libtwc-gpp) are compiled for every
program with that program's twc_gen.h and linked as an archive after the program's own objects
with -z muldefs, so a program's own (different) copy of a library function wins; a library
function is linked only when the program references it.  Hand-reconstructed modules in
libtwc-gpp/clean replace the draft module of the same name.
"""
import collections, json, os, re, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
DAV = os.path.dirname(HERE)                     # src/davinci
REPO = os.path.dirname(os.path.dirname(DAV))
RAMDISK = "/mnt/g/OS2-stage/hdcards/davinci-ramdisk-full"
if os.name == "nt":
    RAMDISK = "G:/OS2-stage/hdcards/davinci-ramdisk-full"

# name: (source dirs below src/davinci, raw export below decomp_native/davinci-arm, original, index dir)
PROGS = {
    "captest":         (["captest"], "enc/captest", "enc/twc/captest", "libtwc-gpp"),
    "pciutil":         (["pciutil"], "enc/pciutil", "enc/twc/pciutil", "pciutil"),
    "TWCEncode_gpp":   (["TWCEncode_gpp"], "enc/TWCEncode_gpp", "enc/twc/TWCEncode_gpp", "TWCEncode_gpp"),
    "TWCAudEnc_gpp":   (["TWCAudEnc_gpp"], "enc/TWCAudEnc_gpp", "enc/twc/TWCAudEnc_gpp", "TWCAudEnc_gpp"),
    "TWCPreproc_gpp":  (["TWCPreproc_gpp"], "enc/TWCPreproc_gpp", "enc/twc/TWCPreproc_gpp", "TWCPreproc_gpp"),
    "twccp_enc":       (["twccp/enc"], "enc/twccp", "enc/twc/twccp", "twccp/enc"),
    "TWCSerialServer_enc": (["TWCSerialServer/enc"], "enc/TWCSerialServer", "enc/twc/TWCSerialServer",
                            "TWCSerialServer/enc"),
    "TWCDecode":       (["TWCDecode"], "dec/TWCDecode", "dec/twc/TWCDecode", "TWCDecode"),
    "mpeg2dump":       (["mpeg2dump"], "dec/mpeg2dump", "dec/twc/mpeg2dump", "mpeg2dump"),
    "disptest":        (["disptest"], "dec/disptest", "dec/twc/disptest", "disptest"),
    "twccp_dec":       (["twccp/dec"], "dec/twccp", "dec/twc/twccp", "twccp/dec"),
    "TWCSerialServer_dec": (["TWCSerialServer/dec"], "dec/TWCSerialServer", "dec/twc/TWCSerialServer",
                            "TWCSerialServer/dec"),
}
LIBDIR = "libtwc-gpp"
LIBC_OBJ = {"stdin", "stdout", "stderr", "optarg", "optind", "opterr", "optopt", "environ", "errno",
            "completed.1", "p.0", "data_start", "_edata", "_end", "__bss_start"}
CLEAN = os.path.join(DAV, LIBDIR, "clean")
DATA_RE = re.compile(r"\b((?:dword|word|byte|qword|unk|off|stru|asc|flt|dbl|funcs|algn)_[0-9A-F]{4,8})\b")
LIBGCC = re.compile(r"^(__aeabi_\w+|__(u)?(div|mod)(si|di)3|__gnu_\w+|__\w+[sd]f[23]|__float\w+|__fix\w+|"
                    r"__extend\w+|__trunc\w+|__div0|__udivmoddi4|__muldi3|__\w+di3|__\w+di2)$")
CFLAGS = ["-std=gnu17", "-O2", "-march=armv5te", "-marm", "-fno-pie", "-fpermissive", "-w",
          "-fno-section-anchors", "-fno-inline", "-fno-ipa-cp", "-fno-ipa-sra", "-fno-ipa-icf",
          "-fno-partial-inlining", "-fno-ipa-vrp", "-fno-isolate-erroneous-paths-dereference",
          "-fno-delete-null-pointer-checks", "-ffunction-sections", "-fno-strict-aliasing", "-fwrapv", "-D_GNU_SOURCE"]


# ---------------------------------------------------------------------------------- convert
LABEL = re.compile(r"(?<=[(,])(\s*)[A-Za-z_]\w*: (?!:)")


def sub_code(text, fn):
    """apply fn to the parts of C text outside string/char literals and comments"""
    out, i, n = [], 0, len(text)
    seg = []
    while i < n:
        c = text[i]
        if c in "\"'" or text.startswith("//", i) or text.startswith("/*", i):
            out.append(fn("".join(seg))); seg = []
            if c in "\"'":
                j = i + 1
                while j < n and text[j] != c and text[j] != "\n":
                    j += 2 if text[j] == "\\" else 1
                j += 1
            elif text[i + 1] == "/":
                j = text.find("\n", i)
            else:
                j = text.find("*/", i) + 2
            if j <= i:
                j = n
            out.append(text[i:j]); i = j
            continue
        seg.append(c); i += 1
    out.append(fn("".join(seg)))
    return "".join(out)


def strip_labels_old(text):
    out, i, n = [], 0, len(text)
    seg = []
    while i < n:
        c = text[i]
        if c in "\"'":
            out.append(LABEL.sub(r"\1", "".join(seg))); seg = []
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            out.append(text[i:j + 1]); i = j + 1
            continue
        if text.startswith("//", i) or text.startswith("/*", i):
            out.append(LABEL.sub(r"\1", "".join(seg))); seg = []
            j = text.find("\n", i) if text[i + 1] == "/" else text.find("*/", i) + 2
            if j < i + 2:
                j = n
            out.append(text[i:j]); i = j
            continue
        seg.append(c); i += 1
    out.append(LABEL.sub(r"\1", "".join(seg)))
    return "".join(out)


def strip_labels(text):
    return sub_code(text, lambda t: LABEL.sub(r"\1", t))


DECL = re.compile(r"^  ((?:const )?(?:unsigned |signed )?[A-Za-z_][\w ]*?(?: \*+| )?)\s*\b([A-Za-z_]\w*)(\[(\d+)\])?; // "
                  r"\[sp\+([0-9A-F]+)h\](.*)$")
TSIZE = {"char": 1, "_BYTE": 1, "unsigned __int8": 1, "__int8": 1, "_BOOL1": 1, "bool": 1, "unsigned char": 1,
         "signed char": 1, "__int16": 2, "unsigned __int16": 2, "short": 2, "unsigned short": 2, "_WORD": 2,
         "__int64": 8, "unsigned __int64": 8, "_QWORD": 8, "double": 8, "long long": 8,
         "unsigned long long": 8}


def tsize(t):
    t = t.strip()
    if t.endswith("*"):
        return 4
    return TSIZE.get(t, 4 if t in ("int", "unsigned int", "_DWORD", "float", "_BOOL4", "unsigned", "long",
                                   "unsigned long", "size_t", "time_t", "pthread_t") else None)


def structify(text):
    """Hex-Rays splits a stack structure whose address is taken (BYREF) into the BYREF variable
    and separate scalars for the following fields; gcc then drops the 'unused' field stores.
    Regroup each such run (by [sp+X] offsets) into one struct and alias the names with macros."""
    lines = text.split("\n")
    out, i = [], 0
    while i < len(lines):
        ln = lines[i]
        out.append(ln)
        if ln != "{":
            i += 1
            continue
        # declaration block of one function
        j = i + 1
        decl = []
        while j < len(lines) and lines[j].strip() and lines[j].startswith("  "):
            decl.append(lines[j]); j += 1
        body_end = j
        while body_end < len(lines) and lines[body_end] != "}":
            body_end += 1
        stack = []
        for k, d in enumerate(decl):
            m = DECL.match(d)
            if m:
                t, n, _, cnt, off, rest = m.groups()
                sz = tsize(t)
                if sz is None:
                    stack = None
                    break
                stack.append((int(off, 16), n, t.strip(), int(cnt) if cnt else None, sz * (int(cnt) if cnt else 1),
                              "BYREF" in rest, k))
        groups = []
        if stack:
            stack.sort()
            cur = None
            for v in stack:
                if v[5]:
                    cur = [v]; groups.append(cur)
                elif cur is not None and v[0] >= cur[-1][0] + cur[-1][4]:
                    cur.append(v)
            groups = [g for g in groups if len(g) > 1]
        if not groups:
            i += 1
            continue
        drop = set()
        new = []
        macros = []
        for gi, g in enumerate(groups):
            base = g[0][0]
            fields, pos = [], base
            for off, n, t, cnt, sz, byref, k in g:
                if off > pos:
                    fields.append(f"_BYTE _pad{off - base:x}[{off - pos}];")
                fields.append(f"{t} {'' if t.endswith('*') else ''}{n}_{''}f{('[%d]' % cnt) if cnt else ''};".replace(" *", " *"))
                pos = off + sz
                drop.add(k)
                macros.append(n)
            name = f"_s{g[0][1]}"
            new.append(f"  struct {{ {' '.join(fields)} }} {name}; // [sp+{base:X}h] Hex-Rays split stack object, regrouped by hr2c")
        for k, d in enumerate(decl):
            if k not in drop:
                new.append(d)
        for g in groups:
            for off, n, *_ in g:
                new.append(f"#define {n} _s{g[0][1]}.{n}_f")
        out.extend(new)
        out.extend(lines[j:body_end])
        out.extend(f"#undef {n}" for n in macros)
        i = body_end
    return "\n".join(out)


def split_args(t, i):
    """t[i] == '(' : return (end index of the matching ')', [argument strings])"""
    depth, start, args, j = 0, i + 1, [], i
    while j < len(t):
        c = t[j]
        if c in "\"'":
            k = j + 1
            while k < len(t) and t[k] != c:
                k += 2 if t[k] == "\\" else 1
            j = k + 1
            continue
        if c in "([{":
            depth += 1
        elif c in ")]}":
            depth -= 1
            if depth == 0:
                args.append(t[start:j])
                return j, args
        elif c == "," and depth == 1:
            args.append(t[start:j]); start = j + 1
        j += 1
    return None, None


def fix_lseek64(t):
    """Hex-Rays shows lseek64(fd, <r1>, lo, hi, whence): the 64-bit offset sits in r2:r3"""
    out, pos = [], 0
    for m in re.finditer(r"\blseek64\(", t):
        if m.start() < pos:
            continue
        end, args = split_args(t, m.end() - 1)
        if end is None or len(args) != 5:
            continue
        fd, _, lo, hi, wh = [a.strip() for a in args]
        out.append(t[pos:m.start()])
        out.append(f"lseek64({fd}, (__int64)__PAIR64__({hi}, {lo}), {wh})")
        pos = end + 1
    out.append(t[pos:])
    return "".join(out)


def convert(path):
    t = open(path, encoding="utf-8").read()
    if '#include "twc_gpp_draft.h"' in t:
        t = t.replace('#include "twc_gpp_draft.h"   /* src/davinci/include */',
                      '#include "hexrays_compat.h"  /* src/davinci/include */\n'
                      '#include "twc_gen.h"         /* <program>/gen: prototypes, data (hr2c.py gen) */')
        t = t.replace("(Hex-Rays pseudo-C, not yet compilable)", "(Hex-Rays pseudo-C made compilable by hr2c.py)")
    t = strip_labels(t)
    t = re.sub(r"__spoils<[^>]*>\s*", "", t)
    t = re.sub(r"\(&((?:off|funcs)_[0-9A-F]+)\)\[", r"\1[", t)     # (&off_X)[i]: element i of the table
    t = fix_lseek64(t)
    t = sub_code(t, lambda c: re.sub(r"\b(\w+): ::(\w+)\b", r"\2", c))       # "handler: ::handler"
    t = sub_code(t, lambda c: re.sub(r"(\*\(_OWORD \*\)\w+ = )(unk_[0-9A-F]+);", r"\1*(const _OWORD *)&\2;", c))
    t = sub_code(t, lambda c: re.sub(r"\bmmap64\(([^(),]+),([^(),]+),([^(),]+),([^(),]+),([^(),]+)\)",
                                     r"mmap64(\1,\2,\3,\4,\5, 0 /* INFERRED: offset on the stack */)", c))
    # TWCFree/TWCCMEMFree return void (DSP DWARF); Hex-Rays passes r0 on as a value
    t = re.sub(r"(\n\s*)return (?:\([^()]*\))?(TWCFree|TWCCMEMFree|TWCMutexDestroy)\(([^;]*)\);",
               r"\1\2(\3);\1return 0;   /* Hex-Rays: r0 after a void call */", t)
    t = re.sub(r"(\n\s*)(\w+) = (?:\([^()]*\))?(TWCFree|TWCCMEMFree|TWCMutexDestroy)\(([^;]*)\);",
               r"\1\3(\4);\1\2 = 0;   /* Hex-Rays: r0 after a void call */", t)
    if "regrouped by hr2c" not in t:
        t = structify(t)
    open(path, "w", encoding="utf-8", newline="\n").write(t)


# ---------------------------------------------------------------------------------- gen
def parse_export(path):
    """address -> (ida name, signature line) of every function of a raw Hex-Rays export."""
    out = {}
    lines = open(path, encoding="utf-8", errors="replace").read().splitlines()
    i = 0
    while i < len(lines):
        if lines[i].startswith(" * FUNCTION : "):
            name = lines[i][14:].strip()
            addr = int(lines[i + 1].split(":")[1].split("..")[0], 16)
            status = lines[i + 2].split(":")[1].strip()
            j = i + 4
            while j < len(lines) and (lines[j].startswith("//") or not lines[j].strip()):
                j += 1
            sig = None
            if status == "hexrays" and j < len(lines):
                k = j
                while k < len(lines) and lines[k] != "{":
                    k += 1
                sig = " ".join(x.strip() for x in lines[j:k]) if k - j < 12 else lines[j]
            out[addr] = (name, sig, status)
            i = j
        i += 1
    return out


def sources(prog):
    dirs, _, _, _ = PROGS[prog]
    own = []
    for d in dirs:
        for fn in sorted(os.listdir(os.path.join(DAV, d))):
            if fn.endswith(".c"):
                own.append(os.path.join(DAV, d, fn))
    lib = []
    if prog.startswith(("TWCDecode", "mpeg2dump", "disptest")) or prog.endswith("_dec"):
        return own, lib, []
    cleaned = {fn for fn in os.listdir(CLEAN) if fn.endswith(".c")}
    for fn in sorted(os.listdir(os.path.join(DAV, LIBDIR))):
        if fn.endswith(".c") and fn not in cleaned:
            lib.append(os.path.join(DAV, LIBDIR, fn))
    return own, lib, [os.path.join(CLEAN, fn) for fn in sorted(cleaned)]


TYPEWORDS = {"int", "void", "char", "short", "long", "unsigned", "signed", "float", "double", "const",
             "volatile", "struct", "union", "enum", "_DWORD", "_BYTE", "_WORD", "_QWORD", "_BOOL4", "_BOOL1",
             "__int64", "__int32", "__int16", "__int8", "__fastcall", "__cdecl", "__noreturn", "bool", "static",
             "size_t", "ssize_t", "if", "while", "for", "switch", "return", "sizeof"}
NAME_RE = re.compile(r"\b([A-Za-z_.][\w.]*)\s*\(")


def func_name(sig):
    """name of the function a Hex-Rays signature line declares (handles int (**f(int a))())."""
    for m in NAME_RE.finditer(sig):
        if m.group(1) not in TYPEWORDS:
            return m
    return None


def unproto(sig):
    """drop the parameter list: an unprototyped declaration (C17) accepts the differing
    argument counts Hex-Rays shows at different call sites of the same function"""
    m = func_name(sig)
    params = sig[m.end():]
    if "..." in params or re.search(r"\b(char|short|_BYTE|_WORD|_BOOL1|bool|float|__int8|__int16)\b(?!\s*\*)", params):
        return sig       # default promotions would make an unprototyped declaration incompatible
    i = m.end()          # just after "name("
    depth = 1
    while i < len(sig) and depth:
        depth += {"(": 1, ")": -1}.get(sig[i], 0)
        i += 1
    return sig[:m.end()] + ")" + sig[i:]


def defined_functions(files):
    """name -> signature of every function defined in the files"""
    out = {}
    for f in files:
        lines = open(f, encoding="utf-8", errors="replace").read().splitlines()
        for ln in lines:      # one-line definitions "T f(args) { ... }"
            if ln[:1].isalpha() and re.search(r"\)\s*\{.*\}", ln) and not ln.startswith(("if", "typedef")):
                m = func_name(ln)
                if m:
                    out.setdefault(m.group(1), ln[:ln.index("{")].strip())
        for i, ln in enumerate(lines[:-1]):
            if not lines[i + 1].startswith("{"):
                continue
            k = i
            while k > 0 and lines[k][:1] in (" ", "\t") and i - k < 12:
                k -= 1
            ln = " ".join(x.strip() for x in lines[k:i + 1])
            if not ln or lines[k][:1] in ("#", "/", "*") or ln.rstrip().endswith(";"):
                continue
            m = func_name(ln)
            if m:
                out.setdefault(m.group(1), ln)
    return out


def rename_sig(sig, newname):
    m = func_name(sig)
    if not m:
        return None
    return sig[:m.start(1)] + newname + sig[m.end(1):]


class Elf:
    def __init__(self, path):
        d = self.d = open(path, "rb").read()
        shoff, = struct.unpack_from("<I", d, 0x20)
        shentsize, shnum, shstrndx = struct.unpack_from("<HHH", d, 0x2E)
        self.secs = []
        for k in range(shnum):
            v = struct.unpack_from("<IIIIIIIIII", d, shoff + k * shentsize)
            self.secs.append(v)
        shs = self.secs[shstrndx]
        self.names = [d[shs[4] + s[0]:d.index(b"\0", shs[4] + s[0])].decode() for s in self.secs]

    def init_bytes(self, addr, size):
        """initial bytes of [addr, addr+size) when it lies in a PROGBITS data section"""
        for s in self.secs:
            if s[1] == 1 and s[2] & 2 and not s[2] & 4 and s[3] <= addr and addr + size <= s[3] + s[5]:
                return self.d[s[4] + addr - s[3]:s[4] + addr - s[3] + size]
        return None

    def object_list(self):
        """every OBJECT symbol: (name, addr, size), symbol-table order"""
        out = []
        for k, s in enumerate(self.secs):
            if s[1] != 2:
                continue
            strs = self.secs[s[6]]
            for i in range(s[5] // 16):
                nm, val, size, info, oth, shn = struct.unpack_from("<IIIBBH", self.d, s[4] + 16 * i)
                if info & 0xF == 1 and size:
                    out.append((self.d[strs[4] + nm:self.d.index(b"\0", strs[4] + nm)].decode(), val, size))
        return out

    def func_list(self):
        out = []
        for s in self.secs:
            if s[1] != 2:
                continue
            strs = self.secs[s[6]]
            for i in range(s[5] // 16):
                nm, val, size, info, oth, shn = struct.unpack_from("<IIIBBH", self.d, s[4] + 16 * i)
                if info & 0xF == 2 and shn:
                    out.append((self.d[strs[4] + nm:self.d.index(b"\0", strs[4] + nm)].decode(), val))
        return out

    def objects(self):
        """named OBJECT symbols (unstripped originals): name -> size"""
        out = {}
        for k, s in enumerate(self.secs):
            if s[1] != 2:  # SHT_SYMTAB
                continue
            strs = self.secs[s[6]]
            for i in range(s[5] // 16):
                nm, val, size, info, oth, shn = struct.unpack_from("<IIIBBH", self.d, s[4] + 16 * i)
                if info & 0xF == 1 and size:
                    n = self.d[strs[4] + nm:self.d.index(b"\0", strs[4] + nm)].decode()
                    out[n] = size
        return out

    def data_ranges(self):
        out = []
        for name, s in zip(self.names, self.secs):
            if s[2] & 2 and not s[2] & 4 and s[3]:
                out.append((s[3], s[3] + s[5], name))
        return out


def gen(prog):
    dirs, raw, orig, idx = PROGS[prog]
    own, lib, clean = sources(prog)
    rawc = os.path.join(REPO, "decomp_native", "davinci-arm", raw + ".c")
    exp = parse_export(rawc)
    index = json.load(open(os.path.join(DAV, idx, "index.json")))
    files = own + lib
    cleandefs = defined_functions(clean)
    objs = {}
    for e in ("enc/twc/captest", "enc/twc/pciutil", orig):
        try:
            for n, sz in Elf(os.path.join(RAMDISK, e)).objects().items():
                objs.setdefault(n, sz)
        except Exception:
            pass
    known = {f["name"] for f in index} | set(objs)
    if lib:
        known |= {f["name"] for f in json.load(open(os.path.join(DAV, LIBDIR, "index.json")))}
    for path in files:
        t = open(path, encoding="utf-8").read()
        ids = set(re.findall(r"\b[A-Za-z]\w*\b", t))
        ren = {x: "_" + x for x in ids if "_" + x in known and x not in known}
        if ren:
            rx = re.compile(r"\b(" + "|".join(map(re.escape, sorted(ren))) + r")\b")
            t2 = sub_code(t, lambda c: rx.sub(lambda m: ren[m.group(1)], c))
            if t2 != t:
                open(path, "w", encoding="utf-8", newline="\n").write(t2)
    defined = defined_functions(files)
    alltext = "".join(open(f, encoding="utf-8", errors="replace").read() for f in files)
    usedval = {n for n, sig in defined.items() if re.match(r"\s*(static\s+)?void\s+(__fastcall\s+)?\w", sig)
               and re.search(r"(=|return|\(|\))\s*(\([^()]*\)\s*)?" + re.escape(n) + r"\(", alltext)}
    if usedval:
        rx = re.compile(r"^((?:static\s+)?)void(\s+(?:__fastcall\s+)?(?:" + "|".join(map(re.escape, usedval)) +
                        r")\()", re.M)
        for path in files:
            t = open(path, encoding="utf-8").read()
            t2 = rx.sub(r"\1int\2", t)  # INFERRED: Hex-Rays says void but callers use r0
            if t2 != t:
                open(path, "w", encoding="utf-8", newline="\n").write(t2)
        defined = defined_functions(files)
    for d in set(DATA_RE.findall(alltext)):
        if d.startswith(("dword_", "word_", "byte_", "qword_")) and re.search(r"\b" + d + r"\s*\[", alltext) \
                and re.search(r"(?<![&\w])" + d + r"\s*(=[^=]|==|!=)", alltext):
            rx = re.compile(r"(?<![&\w])" + d + r"(?=\s*(=[^=]|==|!=))")
            for path in files:
                t = open(path, encoding="utf-8").read()
                t2 = sub_code(t, lambda c: rx.sub(d + "[0]", c))
                if t2 != t:
                    open(path, "w", encoding="utf-8", newline="\n").write(t2)
    text = "".join(open(f, encoding="utf-8", errors="replace").read() for f in files)
    used = set(re.findall(r"\b[A-Za-z_]\w*\b", text))
    gd = os.path.join(DAV, dirs[0], "gen")
    os.makedirs(gd, exist_ok=True)
    protos, stubs = [], []
    seen = set()
    libc = {"main"}
    entries = [(f, exp) for f in index]
    if lib:      # library modules compiled into this program: the captest names and signatures
        cexp = parse_export(os.path.join(REPO, "decomp_native", "davinci-arm", "enc/captest.c"))
        entries += [(f, cexp) for f in json.load(open(os.path.join(DAV, LIBDIR, "index.json")))]
    for f, exp in entries:
        if f["class"] == "crt" or f["start"] not in exp:
            continue
        nm = f["name"]
        if nm in seen or LIBGCC.match(nm) or nm in libc or nm.startswith("."):
            continue
        seen.add(nm)
        idaname, sig, status = exp[f["start"]]
        if sig is None:
            sig = f"int {nm}()"
        sig = defined[nm] if nm in defined else rename_sig(strip_labels(sig), nm)
        if not sig:
            continue
        sig = re.sub(r"^static\s+", "", sig).replace("__noreturn ", "")
        sig = re.sub(r"__spoils<[^>]*>\s*", "", sig)
        protos.append(f"{unproto(sig)};  /* {f['start']:#x} {f['class']}: {sig} */")
        if nm in defined and re.match(r"\s*static\b", defined[nm]):
            protos.pop()      # file-local in the reconstruction: declared where it is defined
            continue
        if nm not in defined and nm not in cleandefs and nm in used:
            ret = sig[:func_name(sig).start(1)].strip()
            body = "{ }" if ret == "void" else "{ return 0; }"
            if f["class"] == "twc":
                stubs.append(f"/* {f['start']:#x}..{f['end']:#x} NOT YET COMPILED: {nm} (no draft body) */\n{sig}\n{body}\n")
            else:
                stubs.append(f"/* {f['start']:#x}..{f['end']:#x} third-party ({f['class']}): INFERRED stub, "
                             f"signature from Hex-Rays */\n{sig}\n{body}\n")
    # data: Hex-Rays dummy names (typed by prefix, initial value from the original image)
    # and named objects of the unstripped originals (captest, pciutil, or the program itself)
    origelf = progelf = Elf(os.path.join(RAMDISK, orig))
    olist = []
    for e in (orig, "enc/twc/captest", "enc/twc/pciutil"):
        try:
            el = Elf(os.path.join(RAMDISK, e))
            olist += [(n, a, sz, el) for n, a, sz in el.object_list()]
        except Exception:
            pass
    byname = {}
    for n, a, sz, el in olist:
        byname.setdefault(n, []).append((a, sz, el))
    def objinfo(n):
        if n in byname:
            return byname[n][0]
        m = re.match(r"^(\w+)_(\d+)$", n)
        if m:
            b, k = m.group(1), int(m.group(2))
            if f"{b}.{k}" in byname:                          # gcc function-local static b.k
                return byname[f"{b}.{k}"][0]
            dup = sorted({(a, sz, el) for a, sz, el in byname.get("_" + b, []) if el is byname["_" + b][0][2]},
                         key=lambda x: x[0])
            if len(dup) > k + 1:                              # IDA's second "_b" -> "b_0" (INFERRED)
                return dup[k + 1]
        return None
    fnames = collections.Counter(f["name"] for f in index)
    fstart = {f["start"]: f["name"] for f in index if f["class"] != "crt" and fnames[f["name"]] == 1
              and f["name"] in seen}
    capelf = Elf(os.path.join(RAMDISK, "enc/twc/captest")) if lib else None
    fstart_cap = {}
    if lib:
        li = json.load(open(os.path.join(DAV, LIBDIR, "index.json")))
        lc = collections.Counter(f["name"] for f in li)
        fstart_cap = {f["start"]: f["name"] for f in li if f["class"] != "crt" and lc[f["name"]] == 1
                      and f["name"] in seen}
    def fstart_of(el):
        return fstart_cap if (capelf is not None and el is capelf) else fstart
    def rodata(el, a):
        return el is not None and any(lo <= a < hi and nm.startswith(".rodata") for lo, hi, nm in el.data_ranges())
    def cstr_at(el, w):
        for lo, hi, nm in el.data_ranges():
            if lo <= w < hi and nm.startswith(".rodata"):
                b = el.init_bytes(w, 1)
                if b is None:
                    return None
                k = w
                out = bytearray()
                while True:
                    c = el.init_bytes(k, 1)
                    if c is None or c == b"\0" or len(out) > 512:
                        break
                    out += c; k += 1
                if out and c == b"\0" and all(32 <= x < 127 or x in (9, 10, 13) for x in out):
                    return out.decode()
        return None
    def cquote(t):
        return '"' + t.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n").replace("\r", "\\r").replace("\t", "\\t") + '"'
    def sym_init(el, a, sz, ctype):
        """word initializer with symbolic pointers: strings as literals, functions by name"""
        b = el.init_bytes(a, sz) if el else None
        if not b or sz % 4:
            return "", False
        vals, sym = [], False
        for (w,) in struct.iter_unpack("<I", b):
            t = cstr_at(el, w) if w else None
            if t is not None:
                vals.append(f"({ctype}){cquote(t)}"); sym = True
            elif w in fstart_of(el):
                vals.append(f"({ctype}){fstart_of(el)[w]}"); sym = True
            else:
                vals.append(f"({ctype}){w:#x}" if ctype != "_DWORD" else hex(w))
        if not any(b):
            return "", False
        return " = {" + ", ".join(vals) + "}", sym

    def init(el, a, sz, elem):
        b = el.init_bytes(a, sz) if el else None
        if not b or not any(b):
            return ""
        fmt = {1: "B", 2: "H", 4: "I", 8: "Q"}[elem]
        vals = struct.unpack_from("<%d%s" % (len(b) // elem, fmt), b)
        return " = " + ("{" + ", ".join(hex(v) for v in vals) + "}" if len(vals) > 1 else hex(vals[0]))
    datas = sorted(set(DATA_RE.findall(text)))
    ext, dfn = [], []
    addrs = sorted(int(d.split("_")[-1], 16) for d in datas)
    owntext = "".join(open(f, encoding="utf-8", errors="replace").read() for f in own)
    for d in datas:
        pre, a = d.split("_")[0], int(d.split("_")[-1], 16)
        # a dummy name used only by library bodies carries a captest address
        origelf = capelf if (capelf is not None and not re.search(r"\b" + d + r"\b", owntext)) else progelf
        nxt = [x for x in addrs if x > a]
        size = min(nxt[0] - a, 4096) if nxt else 256
        typ = {"dword": ("_DWORD", 4), "word": ("_WORD", 2), "byte": ("_BYTE", 1), "qword": ("_QWORD", 8),
               "flt": ("float", 4), "dbl": ("double", 8)}.get(pre)
        if not typ and origelf.init_bytes(a, 4):
            # the table ends at the first word that is neither 0, a small integer nor an address
            # in the image (e.g. the bytes of the strings that follow it in .rodata)
            lo_img = min(x[0] for x in origelf.data_ranges() + [(0x8000, 0, "")])
            hi_img = max(x[1] for x in origelf.data_ranges())
            k = 0
            while k + 4 <= size:
                wb = origelf.init_bytes(a + k, 4)
                if wb is None:
                    break
                (w,) = struct.unpack("<I", wb)
                if w and w >= 0x10000 and not (0x8000 <= w < hi_img):
                    break
                k += 4
            size = max(4, k) if pre in ("off", "funcs", "stru") or k else size
        if pre == "off" and re.search(r"\b" + d + r"\s*\(", text):   # called: a function pointer variable
            wb = origelf.init_bytes(a, 4)
            w = struct.unpack("<I", wb)[0] if wb else 0
            iv = f" = (int (*)()){fstart[w]}" if w in fstart else (f" = (int (*)()){w:#x}" if w else "")
            ro = " const" if rodata(origelf, a) else ""
            ext.append(f"extern int (*{ro} {d})();")
            dfn.append(f"int (*{ro} {d})(){iv};")
            continue
        if typ and re.search(r"\b" + d + r"\s*\[", text):     # indexed: an array of that element type
            n = max(1, size // typ[1])
            if pre == "dword":
                iv, _ = sym_init(origelf, a, n * 4, "_DWORD")
            else:
                iv = init(origelf, a, n * typ[1], typ[1]) if pre not in ("flt", "dbl") else ""
            ro = "const " if rodata(origelf, a) else ""
            ext.append(f"extern {ro}{typ[0]} {d}[];")
            dfn.append(f"{ro}{typ[0]} {d}[{n}]{iv};")
        elif typ:
            ext.append(f"extern {typ[0]} {d};")
            iv = init(origelf, a, typ[1], typ[1]) if pre not in ("flt", "dbl") else ""
            dfn.append(f"{typ[0]} {d}{iv};")
        else:
            ctype = "void *" if pre in ("off", "funcs") else "_DWORD"
            ro = "const " if rodata(origelf, a) else ""
            if pre not in ("off", "funcs") and size % 4:
                ext.append(f"extern {ro}_BYTE {d}[];")
                dfn.append(f"{ro}_BYTE {d}[{max(1, size)}]{init(origelf, a, size, 1)};")
            else:
                iv, sym = sym_init(origelf, a, size, ctype)
                cv = " const" if ro and ctype == "void *" else ""
                tq = f"void *{cv}" if ctype == "void *" else f"{ro}_DWORD"
                ext.append(f"extern {tq} {d}[];")
                dfn.append(f"{tq} {d}[{max(1, size // 4)}]{iv};" + ("  /* original initializer, pointers symbolic */" if sym else ""))
    named = sorted(n for n in used if n not in defined and n not in LIBC_OBJ and n not in seen
                   and not n.startswith(("__", "_IO")) and objinfo(n))
    for n in named:
        a, sz, el = objinfo(n)
        typ = {1: ("_BYTE", 1), 2: ("_WORD", 2), 4: ("_DWORD", 4), 8: ("_QWORD", 8)}.get(sz)
        note = f"/* original object {a:#x}, {sz} bytes{', INFERRED match' if n not in byname else ''} */"
        if typ:
            ext.append(f"extern {typ[0]} {n};  {note}")
            dfn.append(f"{typ[0]} {n}{init(el, a, sz, sz)};")
        elif sz % 4 == 0:
            iv, sym = sym_init(el, a, sz, "_DWORD")
            ro = "const " if rodata(el, a) else ""
            ext.append(f"extern {ro}int {n}[{sz // 4}];  {note}")
            dfn.append(f"{ro}int {n}[{sz // 4}]{iv};")
        else:
            ro = "const " if rodata(el, a) else ""
            ext.append(f"extern {ro}_BYTE {n}[{sz}];  {note}")
            dfn.append(f"{ro}_BYTE {n}[{sz}]{init(el, a, sz, 1)};")
    hdr = [f"/* twc_gen.h - GENERATED by src/davinci/tools/hr2c.py gen {prog}; do not edit.",
           " * Prototypes: Hex-Rays signatures of every function of the original program under the",
           " * reconstruction's names (INFERRED types).  Data: the globals the bodies reference, typed",
           " * by Hex-Rays prefix (dword_ -> _DWORD...) or as byte arrays of the original object size.",
           " * Hex-Rays dword_/byte_ globals are declared as arrays: dword_X and &dword_X both work. */",
           "#ifndef TWC_GEN_H", "#define TWC_GEN_H", ""]
    for f in files:   # hand-recovered data (data_rodata.c): tables Hex-Rays named as strings
        if os.path.basename(f) == "data_rodata.c":
            for m in re.finditer(r"^((?:const )?[\w ]+?)\s+(\w+)\[\d*\]\s*=", open(f).read(), re.M):
                ext.append(f"extern {m.group(1)} {m.group(2)}[];  /* hand-recovered, data_rodata.c */")
    hdr += protos + [""] + ext + ["", "#endif"]
    open(os.path.join(gd, "twc_gen.h"), "w", newline="\n").write("\n".join(hdr) + "\n")
    st = [f"/* stubs.c - GENERATED by src/davinci/tools/hr2c.py gen {prog}; do not edit.",
          " * Third-party functions (TI CMEM, DSP/Link, Codec Engine, ...) the drafts call: empty INFERRED",
          " * stubs so the program links (identification only: those libraries are not reconstructed),",
          " * 3D Crew functions (class twc) that have no draft body (NOT YET COMPILED), and the global data. */",
          '#include "hexrays_compat.h"', '#include "twc_gen.h"', ""] + stubs + [""] + dfn
    open(os.path.join(gd, "stubs.c"), "w", newline="\n").write("\n".join(st) + "\n")
    return gd


# ---------------------------------------------------------------------------------- undedup
def undedup(prog):
    """gendraft replaced a program function by a reference to the libtwc-gpp (captest) function
    OF THE SAME NAME ("identical machine code to ..."), without comparing code.  Check every such
    reference with armmatch's position-independent word signature over the captest symbol size;
    where the code differs, put the program's own Hex-Rays body back."""
    sys.path.insert(0, HERE)
    import armmatch
    dirs, raw, orig, idx = PROGS[prog]
    app = armmatch.load_elf(os.path.join(RAMDISK, orig))
    cap = armmatch.load_elf(os.path.join(RAMDISK, "enc/twc/captest"))
    capsz = {v: sz for n, v, sz in cap[2]}
    rawc = os.path.join(REPO, "decomp_native", "davinci-arm", raw + ".c")
    bodies = {}
    t = open(rawc, encoding="utf-8", errors="replace").read()
    for m in re.finditer(r"/\* =+\n \* FUNCTION : ([^\n]*)\n \* ADDRESS  : 0x([0-9a-f]+) [^\n]*\n \* STATUS   : (\w+)\n \* =+ \*/\n"
                         r"(.*?)(?=\n/\* =+\n \* FUNCTION|\Z)", t, re.S):
        bodies[int(m.group(2), 16)] = m.group(4).rstrip() + "\n"
    index = {f["start"]: f for f in json.load(open(os.path.join(DAV, idx, "index.json")))}
    kept = restored = 0
    for d in dirs:
        for fn in sorted(os.listdir(os.path.join(DAV, d))):
            if not fn.endswith(".c"):
                continue
            path = os.path.join(DAV, d, fn)
            txt = open(path, encoding="utf-8").read()
            def fix(m):
                nonlocal kept, restored
                start, ref = int(m.group(2), 16), int(m.group(3), 16)
                sz = capsz.get(ref)
                if sz and armmatch.words(app, start, sz) == armmatch.words(cap, ref, sz):
                    kept += 1
                    return m.group(0).replace("identical machine code to", "identical machine code (checked: "
                                              "armmatch signature) to")
                restored += 1
                return (m.group(1) + "/* NOT identical to src/davinci/libtwc-gpp %#x (gendraft matched the name "
                        "only); own body: */\n" % ref + bodies.get(start, "/* no Hex-Rays body */\n"))
            txt = re.sub(r"/\* NOT identical to src/davinci/libtwc-gpp 0x([0-9a-f]+) \(gendraft matched the name only\); "
                         r"own body: \*/\n/\* no Hex-Rays body \*/\n",
                         r"/* identical machine code to src/davinci/libtwc-gpp 0x\1: see that module */\n", txt)
            txt2 = re.sub(r"(\* \S+\s+@ 0x([0-9a-f]+)\.\.0x[0-9a-f]+ [^\n]*\n(?: \*[^\n]*\n)*? \* =+ \*/\n)"
                          r"/\* identical machine code to src/davinci/libtwc-gpp 0x([0-9a-f]+): see that module \*/\n",
                          fix, txt)
            if txt2 != txt:
                open(path, "w", encoding="utf-8", newline="\n").write(txt2)
    print(f"{prog}: {kept} library references confirmed identical, {restored} replaced by the program's own body")


def bl_targets(elf, start, size, sys_mod):
    """targets of BL/B instructions (not literal-pool words) in [start, start+size)"""
    b = sys_mod.read(elf, start, size)
    out = []
    for i in range(0, len(b) - 3, 4):
        w = struct.unpack_from("<I", b, i)[0]
        if (w >> 25) & 7 == 5 and (w >> 28) != 0xF:
            off = w & 0xFFFFFF
            if off & 0x800000:
                off -= 1 << 24
            t = start + i + 8 + 4 * off
            if elf[3] <= t < elf[4]:           # literal-pool words can decode as B/BL
                out.append(((w >> 24) & 1, t))
    return out


def namefix(prog):
    """Name the program's unnamed functions (sub_XXXX, nullsub_N) by position: when a named
    program function and the captest function of the same name make the same number of
    BL calls, the k-th call targets are taken as the same function.  A name is assigned
    only when every vote agrees.  Writes index.json (name_src records the evidence)."""
    sys.path.insert(0, HERE)
    import armmatch
    dirs, raw, orig, idx = PROGS[prog]
    app = armmatch.load_elf(os.path.join(RAMDISK, orig))
    cap = armmatch.load_elf(os.path.join(RAMDISK, "enc/twc/captest"))
    capf = {n: (v, sz) for n, v, sz in cap[2]}
    capname = {v: n for n, v, sz in cap[2]}
    for n, v in Elf(os.path.join(RAMDISK, "enc/twc/captest")).func_list():   # size-0 symbols too (libgcc asm)
        capname.setdefault(v & ~1, n)
    capclass = {f["name"]: f["class"] for f in json.load(open(os.path.join(DAV, LIBDIR, "index.json")))}
    ipath = os.path.join(DAV, idx, "index.json")
    index = json.load(open(ipath))
    for f in index:     # earlier runs: re-derive the class
        if (f.get("name_src") or "").startswith("call-position") and f["name"] in capclass:
            f["class"] = capclass[f["name"]]
    byaddr = {f["start"]: f for f in index}
    names = {f["name"] for f in index}
    votes = collections.defaultdict(collections.Counter)
    for f in index:
        if f["name"] not in capf or f["name"].startswith(("sub_", "nullsub")):
            continue
        cv, csz = capf[f["name"]]
        ta = [t for l, t in bl_targets(app, f["start"], min(csz, f["end"] - f["start"]), armmatch) if l]
        tc = [t for l, t in bl_targets(cap, cv, csz, armmatch) if l]
        if len(ta) != len(tc):
            continue
        for x, y in zip(ta, tc):
            g = byaddr.get(x)
            if g and re.match(r"^(sub_[0-9A-F]+|nullsub_\d+)$", g["name"]) and y in capname:
                votes[x][capname[y]] += 1
    n = 0
    for x, c in sorted(votes.items()):
        if len(c) == 1:
            nm = next(iter(c))
            if nm in names:
                continue
            f = byaddr[x]
            f["name_src"] = (f"call-position match: called where captest's same-named callers call {nm} "
                             f"({sum(c.values())} call sites; IDA: {f['name']}) (INFERRED)")
            f["name"] = nm
            f["class"] = capclass.get(nm, f["class"])     # the class of the captest function
            names.add(nm)
            n += 1
    json.dump(index, open(ipath, "w", encoding="utf-8", newline="\n"), indent=0)
    print(f"{prog}: {n} functions named by call position")


def idarename(prog):
    """the draft bodies use IDA's names (sub_XXXX, or IDA's spelling); rename every function to
    the reconstruction's name from index.json (address match against the IDA export json)."""
    dirs, raw, orig, idx = PROGS[prog]
    ida = {f["start"]: f["name"] for f in json.load(open(os.path.join(REPO, "decomp_native", "davinci-arm",
                                                                       raw + ".json")))["functions"]}
    ren = {}
    for f in json.load(open(os.path.join(DAV, idx, "index.json"))):
        a = ida.get(f["start"])
        if a and a != f["name"] and re.match(r"^[A-Za-z_]\w*$", a) and re.match(r"^[A-Za-z_]\w*$", f["name"]):
            ren[a] = f["name"]
    if not ren:
        return
    rx = re.compile(r"\b(" + "|".join(map(re.escape, sorted(ren, key=len, reverse=True))) + r")\b")
    n = 0
    for d in dirs:
        for fn in sorted(os.listdir(os.path.join(DAV, d))):
            if fn.endswith(".c"):
                path = os.path.join(DAV, d, fn)
                t = open(path, encoding="utf-8").read()
                t2 = sub_code(t, lambda c: rx.sub(lambda m: ren[m.group(1)], c))
                if t2 != t:
                    n += 1
                    open(path, "w", encoding="utf-8", newline="\n").write(t2)
    print(f"{prog}: {len(ren)} IDA names mapped, {n} files changed")


# ---------------------------------------------------------------------------------- build
def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def build(prog, O=None):
    O = O or os.path.expanduser("~/os2-stage/hdcards/davinci-arm")
    gd = gen(prog)
    own, lib, clean = sources(prog)
    od = os.path.join(O, prog)
    os.makedirs(od, exist_ok=True)
    inc = ["-I", gd, "-I", os.path.join(DAV, "include")]
    cinc = ["-I", CLEAN, "-I", os.path.join(REPO, "src/ppc/apps/davinci/common"),
            "-I", os.path.join(REPO, "src/ppc/apps/davinci/include")]
    objs, libobjs, errs = [], [], {}
    from concurrent.futures import ThreadPoolExecutor
    def cc(src):
        o = os.path.join(od, os.path.basename(os.path.dirname(src)) + "_" + os.path.basename(src)[:-2] + ".o")
        if os.path.exists(o):
            os.remove(o)
        extra = cinc if src in clean else inc
        return src, o, run(["arm-linux-gnueabi-gcc"] + CFLAGS + extra + ["-c", src, "-o", o])
    with ThreadPoolExecutor(8) as ex:
        for src, o, r in ex.map(cc, own + [os.path.join(gd, "stubs.c")] + lib + clean):
            if r.returncode:
                errs[src] = r.stderr
                continue
            (objs if src in own or src.endswith("stubs.c") else libobjs).append(o)
    exe = os.path.join(od, prog)
    # every library object is linked (the original links whole modules too).  A library copy
    # of a function the program defines itself is weakened and, being unreferenced in its own
    # section (-ffunction-sections), dropped by --gc-sections; every other function is kept
    # with -u so that unreferenced functions stay as in the original.
    def tsyms(o):
        r = run(["arm-linux-gnueabi-nm", "--defined-only", o])
        return [l.split()[2] for l in r.stdout.splitlines() if len(l.split()) == 3 and l.split()[1] == "T"]
    own_syms = set()
    for o in objs:
        own_syms.update(tsyms(o))
    keep = set(own_syms)
    wl = []
    for o in libobjs:
        ls = tsyms(o)
        w = [x for x in ls if x in own_syms]
        keep.update(x for x in ls if x not in own_syms)
        if w:
            o2 = o[:-2] + ".weak.o"
            run(["arm-linux-gnueabi-objcopy"] + [f"--weaken-symbol={x}" for x in w] + [o, o2])
            wl.append(o2)
        else:
            wl.append(o)
    rsp = os.path.join(od, "keep.rsp")
    open(rsp, "w").write("\n".join(f"-Wl,-u,{x}" for x in sorted(keep)) + "\n")
    link = ["arm-linux-gnueabi-gcc", "-no-pie", "-o", exe] + objs + wl + [f"@{rsp}", "-Wl,--gc-sections",
                                                                           "-Wl,-z,muldefs"]
    libs = ["-lpthread", "-lrt", "-lm"]
    r = run(link + libs)
    undef = sorted(set(re.findall(r"undefined reference to `([^']+)'", r.stderr)))
    if undef:
        errs["undefined"] = " ".join(undef)
        r = run(link + ["-Wl,--unresolved-symbols=ignore-all"] + libs)
    if r.returncode:
        errs["link"] = r.stderr
    for k, v in errs.items():
        print(f"== {k}\n{v[:4000]}")
    return exe if os.path.exists(exe) and "link" not in errs else None, errs


def verify(prog, O=None):
    O = O or os.path.expanduser("~/os2-stage/hdcards/davinci-arm")
    exe, errs = build(prog, O)
    dirs, raw, orig, idx = PROGS[prog]
    vd = os.path.join(O, "verify")
    os.makedirs(vd, exist_ok=True)
    if not exe:
        print(f"{prog}: not built")
        return
    own, lib, clean = sources(prog)
    # library banners carry captest addresses: scanned only for captest itself
    srcdirs = [os.path.join(DAV, d) for d in dirs] + ([os.path.join(DAV, LIBDIR)] if prog == "captest" else [])
    r = run(["python3", os.path.join(REPO, "tools/exec_callcmp.py"), "--arch", "arm",
             "--orig", os.path.join(RAMDISK, orig), "--rebuilt", exe,
             "--ida-json", os.path.join(REPO, "decomp_native/davinci-arm", raw + ".json"),
             "--names-json", os.path.join(DAV, idx, "index.json"), "--scope", "twc",
             "--src"] + srcdirs + [os.path.join(DAV, dirs[0], "gen"),
             "--title", prog, "--md", os.path.join(vd, prog + ".md"), "--json", os.path.join(vd, prog + ".json")])
    print(r.stdout, r.stderr[-3000:])


if __name__ == "__main__":
    cmd = sys.argv[1]
    if cmd == "convert":
        for p in sys.argv[2:]:
            convert(p)
    elif cmd == "undedup":
        undedup(sys.argv[2])
    elif cmd == "namefix":
        namefix(sys.argv[2])
    elif cmd == "idarename":
        idarename(sys.argv[2])
    elif cmd == "gen":
        print(gen(sys.argv[2]))
    elif cmd == "build":
        print(build(sys.argv[2], *(sys.argv[3:4]))[0])
    elif cmd == "verify":
        verify(sys.argv[2], *(sys.argv[3:4]))
