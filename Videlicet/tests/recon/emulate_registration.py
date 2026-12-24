"""Run a plug-in's registration function (one function, not an entry point: its callers' other calls stay the scan's) in an x86 emulator (unicorn) and record its evRegister* calls, for registrations the static interpreter
(ida_plugin_parameters.py) cannot evaluate: loops over stack tables filled with x87 arithmetic (2DPatch's control points), counters kept in reused stack slots.

usage: python -I emulate_registration.py <out.json> <plugin.evp> <ENTRIES (a check run, see below) | PLUGIN_INIT | another export | function address, hex> [--data-ok <hex address>[:<length>]]... [--stop-at <hex address>] [--model <hex address>=<model>]... [--replaces <hex>,<hex>...] [--prefix]
       (unicorn is not part of the standard library: PYTHONPATH may name the directory it is installed in; python -I ignores PYTHONPATH, so the script adds
        the directory of VIZ_PYLIB to sys.path when it is set)

The output has the format of ida_plugin_parameters.py ({"<plugin.evp>": {"calls": [...], "error": null, "replaces": "<function>"}}): plugin_catalog_build.py,
given it after the scan files, puts the emulated calls in place of the scan's calls of that registration function (the calls the scan attributes to it, by
their "func"; --replaces names them when the function calls registration helpers the scan attributes to their own address), and keeps the scan's
other calls (other entry points, helpers outside the function).
--prefix: the run may stop at a stub gap (an unhandled import, an unmapped access) after some registrations; the calls it made replace the scan's first calls of
those functions one for one ("prefix": true; the builder checks that each pair is the same SDK call with the same parameter name) and the scan's later calls stay.

What runs: the image is mapped at its preferred base with the section contents of the file (nothing of DllMain / the CRT's static initialisers runs), the
function is called with an empty stack, and each imported function is a stub:
  - evRegister* / evHideParameter / evSet*: recorded with the arguments decoded by the SDK prototype (ida_sdk_types.PROTOS);
  - a small set of CRT functions (printf, sprintf / sprintf_s / _snprintf, strcpy(_s), strcat(_s), strlen, memset, memcpy, operator new / malloc, delete / free, strdup) done in Python;
  - the msvcp80 std::string members the registrations use (constructors, destructor, =, +=, the three operator+), on the VC8 layout (+4 the 16-byte buffer or
    the pointer, +20 the size, +24 the capacity; a capacity under 16 means the text is in the buffer), and std::stringstream as far as construction, << int,
    str() and destruction (the stream object is a Python string keyed by its address);
  - the kernel32 calls of a statically linked CRT's per-thread data and heap (TlsAlloc / TlsGetValue / TlsSetValue / TlsFree, Get/SetLastError,
    GetProcessHeap, HeapAlloc / HeapReAlloc (zeroed, from the emulator's heap) / HeapFree, GetCurrentThreadId, GetSystemInfo (the processor count a sentinel recorded as {"sys": "cpus"}, the other fields poisoned), the critical sections (one thread: no effect),
    InterlockedIncrement / Decrement), stdcall;
  - anything else stops the run with an error (no result is better than a guess).
--model replaces a function of the plug-in by a Python model of the library function it is (named after reading the decompile; the models: `int_to_string`
= boost::lexical_cast<std::string,int>(std::string *result, const int *arg), cdecl, the decimal text of *arg: its stringstream internals are not emulated;
`sprintf` = a statically linked sprintf(char *buffer, const char *format, ...), cdecl, formatted as the sprintf import is: qtrender's 100056B0, which
calls its vsnprintf 10005660 with the size -1 and terminates the text).
--stop-at ends the run (successfully) when execution reaches the address: for a function whose code after its last evRegister* call needs what is not
emulated (AlphaMap's PLUGIN_INIT ends with _unlink("plugin.log") -> DeleteFileA); the caller names the address after reading the disassembly.
ENTRIES runs the entry points ida_plugin_parameters.py starts from (PLUGIN_INIT_EX, PLUGIN_INIT, PLUGIN_INIT_FUNCTION, PLUGIN_NEW_GEOM, those exported) one
after the other and writes {"sweep": true, "calls", "error", "unchecked_reads"}: for comparing every plug-in's emulated registration with its scan; the catalog
builder does not read it (the reads of writable data are listed, not checked).
Every read of a writable section (.data / .bss) is reported: such a value is the file's initial value only if no initialiser or earlier code changes it, which
the caller must establish (from the decompile: --data-ok lists the addresses checked); an unchecked read is an error.
"""
import json
import os
import struct
import sys

if os.environ.get("VIZ_PYLIB"):
    sys.path.insert(0, os.environ["VIZ_PYLIB"])
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import pefile  # noqa: E402
import unicorn  # noqa: E402
from unicorn import x86_const as X  # noqa: E402

import re  # noqa: E402

PROTO_TEXT = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "ida_sdk_types.py"), encoding="utf-8").read()
PROTOS = {}
for name, params in re.findall(r'"(ev\w+)": "void __cdecl \w+\(([^)]*)\);"', PROTO_TEXT):
    kinds = []
    for p in [p.strip() for p in params.split(",") if p.strip() and p.strip() != "void"]:
        t = p.rsplit(" ", 1)[0] if not p.rsplit(" ", 1)[1].startswith("*") else p.rsplit(" ", 1)[0] + " *"
        if "**" in p:
            kinds.append("table")
        elif "*" in p:
            kinds.append("text")
        elif t.startswith("float"):
            kinds.append("float")
        elif t.startswith("bool") or t.startswith("char"):
            kinds.append("byte")
        elif t.startswith("unsigned"):
            kinds.append("uint")
        else:
            kinds.append("int")
    PROTOS[name] = kinds

STUB_BASE, STUB_SIZE = 0x7F000000, 0x10000
STACK_BASE, STACK_SIZE = 0x00100000, 0x00100000
HEAP_BASE, HEAP_SIZE = 0x60000000, 0x01000000
CPU_SENTINEL = 0x7FC9C9C9  # GetSystemInfo's processor count: an argument equal to it is recorded as {"sys": "cpus"} (the machine's, known only at run time)
RETURN = STUB_BASE + STUB_SIZE - 16  # the sentinel return address of the emulated function


def main():
    args = sys.argv[1:]
    out_path, evp, func_arg = args[0], args[1], args[2]
    data_ok = set()
    stop_at = None
    models = {}
    replaces = None
    prefix = False
    rest = args[3:]
    while rest:
        if rest[0] == "--data-ok":
            lo, _, n = rest[1].partition(":")
            data_ok.update(range(int(lo, 16), int(lo, 16) + (int(n, 0) if n else 1)))
            rest = rest[2:]
        elif rest[0] == "--model":
            at, _, model = rest[1].partition("=")
            if model not in ("int_to_string", "sprintf"):
                raise SystemExit("unknown model " + model)
            models[int(at, 16)] = model
            rest = rest[2:]
        elif rest[0] == "--replaces":
            replaces = ",".join("%X" % int(x, 16) for x in rest[1].split(","))
            rest = rest[2:]
        elif rest[0] == "--prefix":
            prefix = True
            rest = rest[1:]
        elif rest[0] == "--stop-at":
            stop_at = int(rest[1], 16)
            rest = rest[2:]
        else:
            raise SystemExit("unknown argument " + rest[0])
    pe = pefile.PE(evp)
    base = pe.OPTIONAL_HEADER.ImageBase
    exports = {e.name.decode().lstrip("_"): base + e.address for e in getattr(pe, "DIRECTORY_ENTRY_EXPORT", None).symbols if e.name} if hasattr(pe, "DIRECTORY_ENTRY_EXPORT") else {}
    sweep = func_arg == "ENTRIES"  # a check run: the entry points ida_plugin_parameters.py starts from, in its order; for comparing with a scan, not for the catalog
    starts = [exports[e] for e in ("PLUGIN_INIT_EX", "PLUGIN_INIT", "PLUGIN_INIT_FUNCTION", "PLUGIN_NEW_GEOM") if e in exports] if sweep else \
        [exports[func_arg] if func_arg in exports else int(func_arg, 16)]
    starts = list(dict.fromkeys(starts))
    func = starts[0] if starts else 0
    load_config = getattr(pe, "DIRECTORY_ENTRY_LOAD_CONFIG", None)
    if load_config is not None and getattr(load_config.struct, "SecurityCookie", 0):  # /GS: the cookie is only compared with itself
        data_ok.update(range(load_config.struct.SecurityCookie, load_config.struct.SecurityCookie + 4))
    size = (pe.OPTIONAL_HEADER.SizeOfImage + 0xFFF) & ~0xFFF
    mu = unicorn.Uc(unicorn.UC_ARCH_X86, unicorn.UC_MODE_32)
    mu.mem_map(base, size)
    mu.mem_write(base, pe.get_memory_mapped_image()[:size])
    writable = []
    for s in pe.sections:
        if s.Characteristics & 0x80000000:  # IMAGE_SCN_MEM_WRITE
            writable.append((base + s.VirtualAddress, base + s.VirtualAddress + max(s.Misc_VirtualSize, s.SizeOfRawData), s.Name.rstrip(b"\0").decode()))
    mu.mem_map(STACK_BASE, STACK_SIZE)
    mu.mem_write(STACK_BASE, b"\xCC" * STACK_SIZE)  # uninitialised stack reads show as 0xCCCCCCCC (-4.3e8 as a float), not as a plausible zero
    mu.mem_map(HEAP_BASE, HEAP_SIZE)
    mu.mem_map(STUB_BASE, STUB_SIZE)
    mu.mem_write(STUB_BASE, b"\xC3" * STUB_SIZE)
    # fs: a TEB whose first field (the SEH chain head, fs:[0]) is -1, for the SEH frames of functions with destructors: a flat-mode GDT entry with base TEB
    teb, gdt = 0x7FFD0000, 0x7FFC0000
    mu.mem_map(teb, 0x1000)
    mu.mem_map(gdt, 0x1000)
    mu.mem_write(teb, struct.pack("<II", 0xFFFFFFFF, 0) + struct.pack("<I", teb) * 2)
    mu.mem_write(teb + 0x18, struct.pack("<I", teb))  # NT_TIB.Self

    def descriptor(base_, limit, access, flags):
        return struct.pack("<Q", (limit & 0xFFFF) | ((base_ & 0xFFFFFF) << 16) | (access << 40) | (((limit >> 16) & 0xF) << 48) | (flags << 52) | ((base_ >> 24) << 56))
    mu.mem_write(gdt + 8, descriptor(teb, 0xFFF, 0xF3, 0x4))  # data, ring 3, present, 32-bit
    mu.mem_write(gdt + 16, descriptor(0, 0xFFFFF, 0x93, 0xC))  # flat data, ring 0, for ss
    mu.reg_write(X.UC_X86_REG_GDTR, (0, gdt, 0x1000 - 1, 0))
    mu.reg_write(X.UC_X86_REG_SS, 16)
    mu.reg_write(X.UC_X86_REG_FS, 8 | 3)
    stubs = {}
    iat = {}
    for entry in getattr(pe, "DIRECTORY_ENTRY_IMPORT", []):
        for imp in entry.imports:
            name = imp.name.decode() if imp.name else "ord%d" % imp.ordinal
            addr = STUB_BASE + 16 * len(stubs)
            stubs[addr] = name
            iat[imp.address] = addr
            mu.mem_write(imp.address, struct.pack("<I", addr))
    heap = [HEAP_BASE]
    calls = []
    problems = []
    data_reads = set()
    state = {"error": None}

    def rd32(a):
        return struct.unpack("<I", mu.mem_read(a, 4))[0]

    def cstr(a, limit=65536):
        if a == 0:
            return None
        out = bytearray()
        while len(out) < limit:
            b = mu.mem_read(a + len(out), 1)[0]
            if b == 0:
                break
            out.append(b)
        return out.decode("latin-1")

    def table(a):
        if a == 0:
            return None
        items = []
        while True:
            p = rd32(a + 4 * len(items))
            if p == 0 or len(items) > 256:
                return items
            items.append(cstr(p))

    def alloc(n):
        a = heap[0]
        heap[0] += (max(n, 1) + 15) & ~15
        return a

    def c_format(fmt, argp):
        out, i, k = [], 0, 0
        while i < len(fmt):
            c = fmt[i]
            if c != "%":
                out.append(c)
                i += 1
                continue
            j = i + 1
            while j < len(fmt) and fmt[j] in "-+ #0123456789.lhI":
                j += 1
            spec, conv = fmt[i:j + 1], fmt[j]
            py = re.sub(r"[lhI]|I64", "", spec)
            if conv == "%":
                out.append("%")
            elif conv in "diuxXc":
                v = rd32(argp + 4 * k)
                k += 1
                if conv in "di":
                    v = struct.unpack("<i", struct.pack("<I", v))[0]
                out.append(py % v if conv != "c" else chr(v & 0xFF))
            elif conv == "s":
                out.append(py % (cstr(rd32(argp + 4 * k)) or "(null)"))
                k += 1
            elif conv in "fgeG":
                v = struct.unpack("<d", mu.mem_read(argp + 4 * k, 8))[0]
                k += 2
                out.append(py % v)
            else:
                raise ValueError("format %r" % spec)
            i = j + 1
        return "".join(out)

    streams = {}  # std::stringstream objects: address -> text
    tls = {}  # TlsAlloc index -> value (one thread)

    def kernel32(short, a):
        """(eax, stdcall argument count) for the kernel32 calls a statically linked CRT makes on its way (per-thread data, its heap), None for another import."""
        if short == "TlsAlloc":
            tls[len(tls) + 1] = 0
            return len(tls), 0
        if short == "TlsGetValue":
            return tls.get(a(0), 0), 1
        if short == "TlsSetValue":
            tls[a(0)] = a(1)
            return 1, 2
        if short == "TlsFree":
            return 1, 1
        if short in ("GetLastError",):
            return 0, 0
        if short == "SetLastError":
            return 0, 1
        if short == "GetProcessHeap":
            return 0x0BAD0000, 0
        if short == "HeapAlloc":
            p_ = alloc(a(2))
            mu.mem_write(p_, b"\0" * a(2))
            return p_, 3
        if short == "HeapFree":
            return 1, 3
        if short == "HeapReAlloc":
            p_ = alloc(a(3))
            mu.mem_write(p_, b"\0" * a(3))
            return p_, 4
        if short == "GetSystemInfo":  # SYSTEM_INFO: dwNumberOfProcessors (+20) is the CPU_SENTINEL, every other field poisoned
            mu.mem_write(a(0), b"\xCC" * 36)
            mu.mem_write(a(0) + 20, struct.pack("<I", CPU_SENTINEL))
            return 0, 1
        if short == "GetCurrentThreadId":
            return 1, 0
        if short in ("EnterCriticalSection", "LeaveCriticalSection", "InitializeCriticalSection", "DeleteCriticalSection"):  # one thread: no effect
            return 0, 1
        if short in ("InterlockedIncrement", "InterlockedDecrement"):
            v_ = (rd32(a(0)) + (1 if short == "InterlockedIncrement" else -1)) & 0xFFFFFFFF
            mu.mem_write(a(0), struct.pack("<I", v_))
            return v_, 1
        return None

    def str_get(obj):
        size, cap = rd32(obj + 20), rd32(obj + 24)
        at = obj + 4 if cap < 16 else rd32(obj + 4)
        return bytes(mu.mem_read(at, size)).decode("latin-1")

    def str_set(obj, text):
        raw = text.encode("latin-1")
        if len(raw) < 16:
            mu.mem_write(obj + 4, raw + b"\0")
            cap = 15
        else:
            buf = alloc(len(raw) + 1)
            mu.mem_write(buf, raw + b"\0")
            mu.mem_write(obj + 4, struct.pack("<I", buf))
            cap = len(raw)
        mu.mem_write(obj + 20, struct.pack("<II", len(raw), cap))

    def stream_of(addr):
        for base_, _ in streams.items():
            if base_ <= addr < base_ + 0x100:
                return base_
        raise ValueError("no stringstream at %08X" % addr)

    BS = "?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@"
    SS = "?$basic_stringstream@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@"

    def string_member(name, this, a):
        """(eax, stack slots the callee pops) for a std::string / stringstream import, None for another import."""
        if name == "??0" + BS + "QAE@XZ":
            str_set(this, "")
            return this, 0
        if name == "??0" + BS + "QAE@PBD@Z":
            str_set(this, cstr(a(0)))
            return this, 1
        if name == "??0" + BS + "QAE@ABV01@@Z":
            str_set(this, str_get(a(0)))
            return this, 1
        if name == "??1" + BS + "QAE@XZ":
            return 0, 0
        if name == "??4" + BS + "QAEAAV01@ABV01@@Z":
            str_set(this, str_get(a(0)))
            return this, 1
        if name == "??4" + BS + "QAEAAV01@PBD@Z":
            str_set(this, cstr(a(0)))
            return this, 1
        if name == "??Y" + BS + "QAEAAV01@ABV01@@Z":
            str_set(this, str_get(this) + str_get(a(0)))
            return this, 1
        if name == "??Y" + BS + "QAEAAV01@PBD@Z":
            str_set(this, str_get(this) + cstr(a(0)))
            return this, 1
        plus = "??$?HDU?$char_traits@D@std@@V?$allocator@D@1@@std@@YA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@"
        if name == plus + "ABV10@0@Z":  # cdecl: (result, const string&, const string&)
            str_set(a(0), str_get(a(1)) + str_get(a(2)))
            return a(0), 0
        if name == plus + "ABV10@PBD@Z":
            str_set(a(0), str_get(a(1)) + cstr(a(2)))
            return a(0), 0
        if name == plus + "PBDABV10@@Z":
            str_set(a(0), cstr(a(1)) + str_get(a(2)))
            return a(0), 0
        if name == "??0" + SS + "QAE@H@Z":
            streams[this] = ""
            return this, 2  # the mode and the hidden "construct the virtual base" flag of a class with a virtual base
        if name == "??_D" + SS + "QAEXXZ":
            streams.pop(stream_of(this), None)
            return 0, 0
        if name == "??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QAEAAV01@H@Z":
            b_ = stream_of(this)
            streams[b_] += str(struct.unpack("<i", struct.pack("<I", a(0)))[0])
            return this, 1
        if name == "?str@" + SS + "QBE?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@2@XZ":
            str_set(a(0), streams[stream_of(this)])
            return a(0), 1
        return None

    def on_model(uc, address, size_, user):
        if address not in models:  # (a range hook fires for its block)
            return
        esp = uc.reg_read(X.UC_X86_REG_ESP)
        ret, result, arg = rd32(esp), rd32(esp + 4), rd32(esp + 8)
        if models[address] == "sprintf":
            text = c_format(cstr(arg), esp + 12)
            uc.mem_write(result, text.encode("latin-1") + b"\0")
            uc.reg_write(X.UC_X86_REG_EAX, len(text))
        else:
            str_set(result, str(struct.unpack("<i", struct.pack("<I", rd32(arg)))[0]))
            uc.reg_write(X.UC_X86_REG_EAX, result)
        uc.reg_write(X.UC_X86_REG_ESP, esp + 4)
        uc.reg_write(X.UC_X86_REG_EIP, ret)

    def on_stub(uc, address, size_, user):
        if address == RETURN:
            uc.emu_stop()
            return
        name = stubs.get(address)
        if name is None:
            return
        esp = uc.reg_read(X.UC_X86_REG_ESP)
        ret = rd32(esp)
        a = lambda i: rd32(esp + 4 + 4 * i)  # noqa: E731
        eax = 0
        short = re.sub(r"^_+|@\d+$", "", name)
        this = uc.reg_read(X.UC_X86_REG_ECX)
        try:
            member = string_member(name, this, a) or kernel32(short, a)
            if member is not None:
                eax, pops = member
                uc.reg_write(X.UC_X86_REG_EAX, eax)
                uc.reg_write(X.UC_X86_REG_ESP, esp + 4 + 4 * pops)
                uc.reg_write(X.UC_X86_REG_EIP, ret)
                return
            if short.startswith("ev"):
                kinds = PROTOS.get(short)
                if kinds is None and re.match(r"ev(?:Register|Hide)", short):
                    raise ValueError("no SDK prototype for " + short)
                kinds = kinds or []  # another SDK call (evShader*, evCreate*, ...): cdecl, nothing recorded, returns 0
                vals = []
                for i, kd in enumerate(kinds):
                    raw = a(i)
                    if kd == "float":
                        vals.append({"float": struct.unpack("<f", struct.pack("<I", raw))[0]})
                    elif kd == "byte":
                        vals.append({"num": raw & 0xFF})
                    elif kd in ("int", "uint") and raw == CPU_SENTINEL:
                        vals.append({"sys": "cpus"})
                    elif kd == "uint":
                        vals.append({"num": raw})
                    elif kd == "int":
                        vals.append({"num": struct.unpack("<i", struct.pack("<I", raw))[0]})
                    elif kd == "text":
                        s = cstr(raw)
                        vals.append({"str": s} if s is not None else {"num": 0})
                    else:
                        t = table(raw)
                        vals.append({"strs": t} if t is not None else {"num": 0})
                if re.match(r"ev(?:Register|Hide)", short):  # what ida_plugin_parameters.py records; evSet* / evShader* / evCreate* are run but not part of the catalog
                    calls.append({"call": short, "args": vals, "dynamic": False, "func": "%X" % func, "emulated": True})
            elif short in ("sprintf", "_sprintf"):
                text = c_format(cstr(a(1)), esp + 12)
                uc.mem_write(a(0), text.encode("latin-1") + b"\0")
                eax = len(text)
            elif short in ("snprintf", "_snprintf"):  # (buffer, count, format, ...): no terminator when the text fills count, -1 when it does not fit
                text = c_format(cstr(a(2)), esp + 16).encode("latin-1")
                n = a(1)
                uc.mem_write(a(0), text[:n] + (b"\0" if len(text) < n else b""))
                eax = len(text) if len(text) <= n else 0xFFFFFFFF
            elif short == "printf":  # console output: formatted (its length is the result), not written anywhere
                eax = len(c_format(cstr(a(0)), esp + 8))
            elif short in ("sprintf_s", "_sprintf_s"):
                text = c_format(cstr(a(2)), esp + 16)
                uc.mem_write(a(0), text.encode("latin-1") + b"\0")
                eax = len(text)
            elif short in ("strcpy", "strcpy_s"):
                src = a(1) if short == "strcpy" else a(2)
                uc.mem_write(a(0), cstr(src).encode("latin-1") + b"\0")
                eax = a(0) if short == "strcpy" else 0
            elif short in ("strcat", "strcat_s"):
                src = a(1) if short == "strcat" else a(2)
                uc.mem_write(a(0), (cstr(a(0)) + cstr(src)).encode("latin-1") + b"\0")
                eax = a(0) if short == "strcat" else 0
            elif short == "strlen":
                eax = len(cstr(a(0)))
            elif short == "memset":
                uc.mem_write(a(0), bytes([a(1) & 0xFF]) * a(2))
                eax = a(0)
            elif short == "memcpy":
                uc.mem_write(a(0), bytes(uc.mem_read(a(1), a(2))))
                eax = a(0)
            elif short in ("??2@YAPAXI@Z", "??_U@YAPAXI@Z", "malloc"):
                eax = alloc(a(0))
                uc.mem_write(eax, b"\0" * a(0))
            elif short in ("??3@YAXPAX@Z", "??_V@YAXPAX@Z", "free"):
                pass
            elif short in ("strdup", "_strdup"):
                s = cstr(a(0)).encode("latin-1") + b"\0"
                eax = alloc(len(s))
                uc.mem_write(eax, s)
            else:
                raise ValueError("unhandled import " + name)
        except Exception as e:  # noqa: BLE001
            state["error"] = "%s (call from %08X)" % (e, ret)
            uc.emu_stop()
            return
        uc.reg_write(X.UC_X86_REG_EAX, eax)
        uc.reg_write(X.UC_X86_REG_ESP, esp + 4)
        uc.reg_write(X.UC_X86_REG_EIP, ret)

    def on_read(uc, access, address, size_, value, user):
        for lo, hi, _ in writable:
            if lo <= address < hi:
                data_reads.add(address)
                return

    mu.hook_add(unicorn.UC_HOOK_CODE, on_stub, begin=STUB_BASE, end=STUB_BASE + STUB_SIZE)
    mu.hook_add(unicorn.UC_HOOK_MEM_READ, on_read)
    for at in models:
        mu.hook_add(unicorn.UC_HOOK_CODE, on_model, begin=at, end=at)
    for func in starts:
        if state["error"]:
            break
        esp = STACK_BASE + STACK_SIZE - 0x100
        mu.mem_write(esp, struct.pack("<I", RETURN))
        mu.reg_write(X.UC_X86_REG_ESP, esp)
        try:
            mu.emu_start(func, stop_at if stop_at is not None else RETURN, timeout=30 * 1000 * 1000, count=50_000_000)
            if mu.reg_read(X.UC_X86_REG_EIP) not in (RETURN, stop_at) and not state["error"]:
                state["error"] = "the run did not end (instruction limit or timeout) at %08X" % mu.reg_read(X.UC_X86_REG_EIP)
        except unicorn.UcError as e:
            state["error"] = state["error"] or "emulation: %s at %08X" % (e, mu.reg_read(X.UC_X86_REG_EIP))
    # reads of writable data: the IAT slots the stubs replaced are not data
    unchecked = sorted(r for r in data_reads if not any(i <= r < i + 4 for i in iat) and r not in data_ok)
    if sweep:
        result = {evp: {"calls": calls, "error": state["error"], "sweep": True, "unchecked_reads": ["%08X" % r for r in unchecked]}}
        json.dump(result, open(out_path, "w", encoding="utf-8"), indent=1)
        print("%s: %d calls, error %s, %d unchecked reads" % (os.path.basename(evp), len(calls), state["error"], len(unchecked)))
        return
    stopped = None
    if prefix and state["error"] and not state["error"].startswith("reads of"):
        stopped, state["error"] = state["error"], None
    if unchecked and not state["error"]:
        state["error"] = "reads of writable data not checked against initialisers: " + " ".join("%08X" % r for r in unchecked[:20])
    if prefix:
        result = {evp: {"calls": calls if not state["error"] else [], "error": state["error"], "replaces": replaces or "%X" % func, "prefix": True,
                        "stopped": stopped, "data_reads": ["%08X" % r for r in sorted(data_reads)], "unchecked_reads": ["%08X" % r for r in unchecked]}}
        json.dump(result, open(out_path, "w", encoding="utf-8"), indent=1)
        print("%s: %d calls (prefix), stopped %s, error %s" % (os.path.basename(evp), len(calls), stopped, state["error"]))
        return
    result = {evp: {"calls": calls if not state["error"] else [], "error": state["error"], "replaces": replaces or "%X" % func,
                    "data_reads": ["%08X" % r for r in sorted(data_reads)], "unchecked_reads": ["%08X" % r for r in unchecked]}}
    json.dump(result, open(out_path, "w", encoding="utf-8"), indent=1)
    print("%s: %d calls, error %s" % (os.path.basename(evp), len(calls), state["error"]))


if __name__ == "__main__":
    main()
