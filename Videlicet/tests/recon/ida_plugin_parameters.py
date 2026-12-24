"""Extract the plugin registration (evRegister* calls with their literal arguments) of function / geometry / device plugins with idalib.

usage: python ida_plugin_parameters.py <out.json> <plugin.evp> [<plugin.evp> ...]

Each .evp must be a COPY (idalib writes an .i64 next to it). For every plugin the output holds the calls of the evRegister* functions of the SDK
(viz\\src\\evPlugin_PLUGINEXTERN.h gives the signatures) in call order, with the arguments evaluated from the ctree: numbers, string literals (also string
constants addressed through a data pointer or an element of a global pointer table), and `const char**` arrays (a global table read until its null pointer, or
the stack slots a function fills with string constants before the call). An argument that cannot be evaluated is written as {"expr": "<text>"}.

The registration code is interpreted statically from the plugin's entry points (PLUGIN_INIT_EX, PLUGIN_INIT, PLUGIN_INIT_FUNCTION, PLUGIN_NEW_GEOM): straight-line
code, `if` / `switch` whose condition is a known constant (the branch taken is the one evaluated; a condition that is not known makes the registrations inside it
"uncertain", which the catalog builder reports), counted loops (`for` / `do` / `while` run while their condition evaluates, at most 1024 times), sprintf / strcpy /
strcat into stack buffers, MSVC std::string temporaries built from literals (`std::string::string(obj, "text")`, read back through the SSO pointer pattern), helpers
of the plugin (expanded where they are called, their arguments bound), and virtual calls on an object created by a `new` + constructor sequence (the Data* family:
`handler = CreateDataHandler(); evRegisterPlugin(handler->getPluginName())`, resolved through the vtable the constructor installs; the method's returned literal is the
value). Nothing else is guessed: a value that is not known stays {"expr": ...}.
"""
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # python -I does not add the script directory
import idapro
import ida_sdk_types

idapro.enable_console_messages(False)
out_path = sys.argv[1]
results = {}

import ida_bytes
import ida_funcs
import ida_hexrays
import ida_ida
import ida_idaapi
import ida_idp
import ida_name
import ida_ua
import ida_xref
import idautils

ida_hexrays.init_hexrays_plugin()
H = ida_hexrays

SIGNATURE_ARGS = {"evRegisterParameterRadio": 4, "evRegisterParameterList": 6, "evRegisterParameterHList": 7}
TABLE_ARG = {"evRegisterParameterRadio": 3, "evRegisterParameterList": 3, "evRegisterParameterHList": 3}
MAX_LOOP = 1024
# Environment variables a registration reads with getenv that are set nowhere on the three units: not in the system / user environment of their registry hives
# (E:\ and I:\ Windows\System32\config\SYSTEM, SOFTWARE, DEFAULT and every Users\*\NTUSER.DAT; the i2HD image's Default User hive; searched as ASCII and
# UTF-16LE) and not in a .bat / .cmd / .ps1 / .lnk / .ini under TWC, vizrt or the I2* profiles. DropShadow / Emboss (PLUGIN_INIT 10001000) register their
# "Recompile" button (DropShadow) or leave it visible (Emboss) only when it is set.
UNSET_ENVIRONMENT = {"VIZ_SHADER_DEBUG"}
TRACE = bool(__import__("os").environ.get("VIZ_IDA_TRACE"))  # a file name: the interpreter's steps are written there
_TRACE_FILE = open(__import__("os").environ["VIZ_IDA_TRACE"], "w", encoding="utf-8") if TRACE else None


def trace(text):
    _TRACE_FILE.write(text + "\n")
    _TRACE_FILE.flush()
STATICS = {}   # "global.member" -> constant stored there at registration time (`trio_loadable.offset_`)
GASSIGN = {}   # (global object address, element) -> value assigned at run time (`sOverlayMode[3] = "Scaling";`), over all decompiled functions of the plugin
CFUNCS = {}    # function address -> cfunc


class Stop(Exception):
    """control flow: return / break / continue"""

    def __init__(self, kind, value=None):
        Exception.__init__(self, kind)
        self.kind, self.value = kind, value


def pointer_size():
    return 8 if ida_ida.inf_is_64bit() else 4


def read_ptr(ea):
    return ida_bytes.get_qword(ea) if pointer_size() == 8 else ida_bytes.get_dword(ea)


def read_cstring(ea):
    if ea in (0, ida_idaapi.BADADDR):
        return None
    out = bytearray()
    for i in range(4096):
        b = ida_bytes.get_byte(ea + i)
        if b == 0:
            return out.decode("latin-1")
        out.append(b)
    return None


def printable(s):
    return all(c in "\t\n\r" or 32 <= ord(c) < 127 or ord(c) >= 128 for c in s)  # bytes 128..255 are kept as they are (the texts are Windows-1252 bytes; the catalog is written 1:1 as latin-1)


def string_at(ea):
    s = read_cstring(ea)
    return s if s is not None and printable(s) else None


def read_table(ea, limit=256):
    """A table of string pointers ending at its null pointer (None when it is not one)."""
    items = []
    for i in range(limit):
        p = read_ptr(ea + i * pointer_size())
        if p == 0:
            return items or None
        s = string_at(p)
        if s is None or s == "" and not items:
            return None
        items.append(s)
    return None


def literal(text):
    text = text.strip()
    try:
        return {"num": int(text, 0)}
    except ValueError:
        pass
    try:
        return {"float": float(text.rstrip("fF"))}
    except ValueError:
        return None


def indexed_reference(insn_ea, target):
    """True when the instruction at insn_ea addresses `target` only as the displacement of an indexed operand (`movsx eax, byte ptr [ecx+X]`): a table that
    happens to start at or before an import slot named evRegister* (Accom_Axess's statically linked CRT `output` reads its __lookuptable through such a
    displacement), not a use of the function."""
    insn = ida_ua.insn_t()
    if not ida_ua.decode_insn(insn, insn_ea):
        return False
    if ida_idp.is_call_insn(insn):
        return False
    for op in insn.ops:
        if op.type == ida_ua.o_void:
            break
        if op.type == ida_ua.o_mem and op.addr == target:
            return False
    return any(op.type in (ida_ua.o_displ, ida_ua.o_phrase) for op in insn.ops if op.type != ida_ua.o_void)


def strip_casts(e):
    while e.op == H.cot_cast:
        e = e.x
    return e


def callee_name(e):
    if e.op != H.cot_obj:
        return None
    name = ida_name.get_name(e.obj_ea)
    dname = ida_name.demangle_name(name, 0) or name
    for prefix in ("__imp__", "__imp_", "j__", "j_"):
        if dname.startswith(prefix):
            dname = dname[len(prefix):]
    while dname.startswith("_") and not dname.startswith("__"):
        dname = dname[1:]
    return dname


def c_format(fmt, args):
    """sprintf with C conversions; None when an argument is not known."""
    out = []
    i = 0
    k = 0
    while i < len(fmt):
        c = fmt[i]
        if c != "%":
            out.append(c)
            i += 1
            continue
        m = re.match(r"%([-+ #0]*)(\d*)(?:\.(\d*))?(hh|h|ll|l|I64|I32|I)?([diouxXfFeEgGcs%])", fmt[i:])
        if not m:
            return None
        flags, width, prec, _, conv = m.groups()
        i += m.end()
        if conv == "%":
            out.append("%")
            continue
        if k >= len(args):
            return None
        v = args[k]
        k += 1
        if v is None:
            return None
        spec = "%" + flags + width + ("." + prec if prec is not None else "")
        if conv in "diouxX":
            if "num" not in v:
                return None
            out.append((spec + ("d" if conv in "di" else conv)) % v["num"])
        elif conv in "fFeEgG":
            val = v.get("float", v.get("num"))
            if val is None:
                return None
            out.append((spec + conv) % float(val))
        elif conv == "c":
            if "num" not in v:
                return None
            out.append(chr(v["num"] & 0xFF))
        else:
            if "str" not in v:
                return None
            out.append((spec + "s") % v["str"])
    return "".join(out)


def is_known(v):
    return v is not None and not isinstance(v, Obj) and any(k in v for k in ("num", "float", "str", "strs", "fieldref"))


class Budget(Exception):
    """the interpreter ran past its step budget for one plug-in file (a loop the static evaluation cannot bound)"""


STEP_BUDGET = 200000


class Obj:
    """A C++ object created by `new` whose vtable the constructor installs."""

    def __init__(self):
        self.vtable = None   # the vtable at object offset 0 (the one a virtual call through the object's own type uses)
        self.vtables = {}    # object offset -> vtable address (multiple inheritance)
        self.fields = {}     # member name -> text (std::string members assigned by operator=)

    def __contains__(self, key):  # an object is no constant: every `"num" in value` test is false
        return False

    def get(self, key, default=None):
        return default


class Env:
    def __init__(self):
        self.vars = {}      # lvar index -> value dict / Obj / None
        self.elems = {}     # (lvar index, element) -> value (stack arrays)
        self.strings = {}   # stack offset of a std::string object -> str
        self.buffers = {}   # (lvar index, start element) -> str (char arrays written by sprintf / strcpy)
        self.objs = {}      # lvar index of a stack object -> Obj (its address was passed to a callee as `this`)

    def copy(self):
        e = Env()
        e.vars, e.elems, e.strings, e.buffers, e.objs = dict(self.vars), dict(self.elems), dict(self.strings), dict(self.buffers), dict(self.objs)
        return e

    def merge(self, other):
        """After two paths: keep what both agree on."""
        for table_name in ("vars", "elems", "strings", "buffers", "objs"):
            mine, theirs = getattr(self, table_name), getattr(other, table_name)
            for k in list(mine):
                if k not in theirs or theirs[k] != mine[k]:
                    mine[k] = None


class Interp:
    def __init__(self, targets, reg_funcs, calls, exports):
        self.targets, self.reg_funcs, self.calls, self.exports = targets, reg_funcs, calls, exports
        self.certain = True
        self.last_new = None
        self.steps = 0
        self.depth = 0
        self.visited = set()

    # ---- functions -------------------------------------------------------------------------------------------------------
    def cfunc(self, fea):
        if fea not in CFUNCS:
            cfunc = H.decompile(fea)
            if cfunc is None:
                raise RuntimeError("decompilation failed")
            CFUNCS[fea] = cfunc
        return CFUNCS[fea]

    def run(self, fea, bindings=None, this=None):
        """Executes a function; returns the value of its return statement (or None)."""
        if self.depth > 6:
            return None
        try:
            cfunc = self.cfunc(fea)
        except Exception as ex:  # noqa: BLE001
            self.calls.append({"func": "%X" % fea, "decompile_failed": str(ex)})
            return None
        self.visited.add(fea)
        env = Env()
        arg_idx = [i for i, lv in enumerate(cfunc.get_lvars()) if lv.is_arg_var]
        if bindings:
            for i, b in zip(arg_idx, bindings):
                env.vars[i] = b
        have = len(bindings) if bindings else 0
        if have < len(arg_idx) and cfunc.get_lvars()[arg_idx[have]].name == "this" and self.last_new is not None:
            # `if (operator new(n) != nullptr) return ctor();`: the decompiler drops the `this` the allocation left in a register
            env.vars[arg_idx[have]] = self.last_new
        if TRACE:
            trace("  enter %X bindings=%s" % (fea, [type(b).__name__ + (":" + str(b)[:40] if isinstance(b, dict) else "") for b in (bindings or [])]))
        self.depth += 1
        before = len(self.calls)
        try:
            self.block(cfunc, cfunc.body.cblock, env)
        except Stop as s:
            result = s.value if s.kind == "return" else None
        else:
            result = None
        finally:
            self.depth -= 1
        for c in self.calls[before:]:
            c.setdefault("func", "%X" % fea)
        if TRACE:
            trace("  run %X (%s) -> %s" % (fea, ida_name.get_name(fea), result))
        return result

    # ---- statements ------------------------------------------------------------------------------------------------------
    def block(self, cfunc, cblock, env):
        stmts = list(cblock)
        i = 0
        while i < len(stmts):
            try:
                self.stmt(cfunc, stmts[i], env)
            except Stop as s:
                if s.kind != "goto":
                    raise
                target = [k for k, st in enumerate(stmts) if st.label_num == s.value]
                if not target:  # the label is in an enclosing block
                    raise
                i = target[0]
                continue
            i += 1

    def uncertain(self, cfunc, fn, env):
        was = self.certain
        self.certain = False
        try:
            fn()
        finally:
            self.certain = was

    def stmt(self, cfunc, ins, env):
        self.steps += 1
        if self.steps > STEP_BUDGET:
            raise Budget()
        op = ins.op
        if op == H.cit_block:
            self.block(cfunc, ins.cblock, env)
        elif op == H.cit_expr:
            self.expr(cfunc, ins.cexpr, env)
        elif op == H.cit_empty:
            pass
        elif op == H.cit_return:
            value = self.eval(cfunc, ins.creturn.expr, env) if ins.creturn.expr is not None and ins.creturn.expr.op != H.cot_empty else None
            raise Stop("return", value)
        elif op == H.cit_break:
            raise Stop("break")
        elif op == H.cit_continue:
            raise Stop("continue")
        elif op == H.cit_if:
            c = self.truth(self.eval(cfunc, ins.cif.expr, env))
            if TRACE:
                trace("  if %s -> %s" % (ins.cif.expr.dstr()[:100], c))
            if c is True:
                self.stmt(cfunc, ins.cif.ithen, env)
            elif c is False:
                if ins.cif.ielse is not None:
                    self.stmt(cfunc, ins.cif.ielse, env)
            else:
                a, b = env.copy(), env.copy()
                stops = []
                for branch, e in ((ins.cif.ithen, a), (ins.cif.ielse, b)):
                    if branch is None:
                        continue
                    try:
                        self.uncertain(cfunc, lambda: self.stmt(cfunc, branch, e), e)
                    except Stop as s:
                        stops.append(s)
                a.merge(b)
                env.vars, env.elems, env.strings, env.buffers, env.objs = a.vars, a.elems, a.strings, a.buffers, a.objs
                if len(stops) == 2 and stops[0].kind == stops[1].kind:
                    raise stops[0]
        elif op in (H.cit_for, H.cit_while, H.cit_do):
            self.loop(cfunc, ins, env)
        elif op == H.cit_switch:
            self.switch(cfunc, ins.cswitch, env)
        elif op == H.cit_goto:
            raise Stop("goto", ins.cgoto.label_num)
        else:
            pass

    def loop(self, cfunc, ins, env):
        if ins.op == H.cit_for:
            loop, body = ins.cfor, ins.cfor.body
            if loop.init is not None and loop.init.op != H.cot_empty:
                self.expr(cfunc, loop.init, env)
        elif ins.op == H.cit_while:
            loop, body = ins.cwhile, ins.cwhile.body
        else:
            loop, body = ins.cdo, ins.cdo.body
        count = 0
        while count < MAX_LOOP:
            if ins.op != H.cit_do or count > 0:
                c = self.truth(self.eval(cfunc, loop.expr, env))
                if c is False:
                    return
                if c is None:  # the loop count is not known: the body once, uncertainly
                    try:
                        self.uncertain(cfunc, lambda: self.stmt(cfunc, body, env), env)
                    except Stop as s:
                        if s.kind == "return":
                            raise
                    return
            try:
                self.stmt(cfunc, body, env)
            except Stop as s:
                if s.kind == "break":
                    return
                if s.kind == "return":
                    raise
            if ins.op == H.cit_for and loop.step is not None and loop.step.op != H.cot_empty:
                self.expr(cfunc, loop.step, env)
            count += 1
        if cfunc.entry_ea in self.reg_funcs:  # a loop of a registration function that did not end: the registration is not decided (a loop in a library function only leaves its value unknown)
            self.calls.append({"func": "%X" % cfunc.entry_ea, "loop_limit": True})

    def switch(self, cfunc, sw, env):
        v = self.eval(cfunc, sw.expr, env)
        known = v is not None and "num" in v
        cases = list(sw.cases)
        start = None
        if known:
            for i, case in enumerate(cases):
                if v["num"] in list(case.values):
                    start = i
                    break
            if start is None:
                for i, case in enumerate(cases):
                    if not list(case.values):
                        start = i
                        break
            if start is None:
                return
            try:
                for case in cases[start:]:  # fall through until a break
                    self.block(cfunc, case.cblock, env)
            except Stop as s:
                if s.kind != "break":
                    raise
            return
        envs = []
        for case in cases:
            e = env.copy()
            try:
                self.uncertain(cfunc, lambda: self.block(cfunc, case.cblock, e), e)
            except Stop as s:
                if s.kind == "return":
                    raise
            envs.append(e)
        for e in envs:
            env.merge(e)

    # ---- expressions -----------------------------------------------------------------------------------------------------
    @staticmethod
    def truth(v):
        if v is None:
            return None
        if isinstance(v, Obj):
            return True
        if "num" in v:
            return v["num"] != 0
        if "float" in v:
            return v["float"] != 0
        if "str" in v or "strs" in v or "obj" in v:
            return True
        return None

    def expr(self, cfunc, e, env):
        """An expression statement: assignments, calls."""
        e = strip_casts(e)
        if e.op == H.cot_asg:
            value = self.eval(cfunc, e.y, env)
            if TRACE:
                trace("  asg %s = %s" % (e.dstr()[:90], value))
            self.assign(cfunc, e.x, value, env)
            return value
        if e.op in (H.cot_preinc, H.cot_postinc, H.cot_predec, H.cot_postdec):
            x = strip_casts(e.x)
            v = self.eval(cfunc, x, env)
            step = 1 if e.op in (H.cot_preinc, H.cot_postinc) else -1
            if x.op == H.cot_var:
                if v is not None and "num" in v:
                    env.vars[x.v.idx] = {"num": v["num"] + step}
                elif v is not None and "str" in v and isinstance(v, dict):  # a char pointer walking a string constant
                    env.vars[x.v.idx] = {"str": v["str"], "pos": v.get("pos", 0) + step}
                else:
                    env.vars[x.v.idx] = None
            elif x.op == H.cot_idx and strip_casts(x.x).op == H.cot_var and x.y.op == H.cot_num:  # `--sEnabledDisabled[0]`: a stack slot reused as the loop counter
                key = (strip_casts(x.x).v.idx, x.y.numval())
                env.elems[key] = {"num": v["num"] + step} if v is not None and "num" in v else None
            return v
        if e.op in (H.cot_asgadd, H.cot_asgsub, H.cot_asgmul, H.cot_asgbor, H.cot_asgband, H.cot_asgxor, H.cot_asgshl, H.cot_asgsshr, H.cot_asgushr):
            x = strip_casts(e.x)
            a, b = self.eval(cfunc, x, env), self.eval(cfunc, e.y, env)
            r = None
            if a is not None and b is not None and "num" in a and "num" in b:
                n, m = a["num"], b["num"]
                r = {"num": {H.cot_asgadd: n + m, H.cot_asgsub: n - m, H.cot_asgmul: n * m, H.cot_asgbor: n | m, H.cot_asgband: n & m, H.cot_asgxor: n ^ m,
                             H.cot_asgshl: n << m, H.cot_asgsshr: n >> m, H.cot_asgushr: n >> m}[e.op]}
            if x.op == H.cot_var:
                env.vars[x.v.idx] = r
            elif x.op == H.cot_idx and strip_casts(x.x).op == H.cot_var and x.y.op == H.cot_num:  # `sControlChannel[0] += 44`: a counter in a reused stack slot
                env.elems[(strip_casts(x.x).v.idx, x.y.numval())] = r
            return r
        if e.op == H.cot_call:
            return self.call(cfunc, e, env)
        if e.op == H.cot_comma:
            self.expr(cfunc, e.x, env)
            return self.expr(cfunc, e.y, env)
        return self.eval(cfunc, e, env)

    def assign(self, cfunc, x, value, env):
        x = strip_casts(x)
        if x.op == H.cot_var:
            lv = cfunc.get_lvars()[x.v.idx]
            if isinstance(value, Obj):
                env.vars[x.v.idx] = value
            else:
                env.vars[x.v.idx] = value if is_known(value) else None
            if is_known(value) and "str" in value and lv.is_stk_var():
                env.elems[(x.v.idx, 0)] = value  # a string pointer in a stack slot: element 0 of a table that may continue in the next slots
            return
        if x.op == H.cot_idx and x.x.op == H.cot_var and x.y.op == H.cot_num:
            env.elems[(x.x.v.idx, x.y.numval())] = value if is_known(value) else None
            return
        if x.op == H.cot_idx and x.x.op == H.cot_obj and x.y.op == H.cot_num:
            GASSIGN[(x.x.obj_ea, x.y.numval())] = value if is_known(value) else {"expr": "?"}
            return
        if x.op == H.cot_obj and is_known(value):
            GASSIGN[(x.obj_ea, 0)] = value
            return
        if x.op in (H.cot_memref, H.cot_memptr) and isinstance(value, dict) and "num" in value:  # `description.offset_ = 4` on a global object
            base = strip_casts(x.x)
            if base.op == H.cot_obj:
                STATICS[ida_name.get_name(base.obj_ea) + "." + x.dstr().split(".")[-1].split("->")[-1]] = value["num"]
        if isinstance(value, dict) and "addr" in value:  # `*(_DWORD *)this = &X::vftable` / `*((_DWORD *)this + 3) = &Y::vftable`
            target = None
            if x.op == H.cot_ptr:
                inner = strip_casts(x.x)
                if inner.op == H.cot_var:
                    target = (inner.v.idx, 0)
                elif inner.op == H.cot_add and strip_casts(inner.x).op == H.cot_var and inner.y.op == H.cot_num:
                    ptr_t = inner.x.type
                    elt = ptr_t.get_pointed_object().get_size() if ptr_t.is_ptr() else 1
                    target = (strip_casts(inner.x).v.idx, inner.y.numval() * (elt if 0 < elt < 0x7FFFFFFF else 1))
            elif x.op == H.cot_idx and x.y.op == H.cot_num and strip_casts(x.x).op == H.cot_var:  # `v1[3] = &Y::vftable`
                elt = x.type.get_size()
                target = (strip_casts(x.x).v.idx, x.y.numval() * (elt if 0 < elt < 0x7FFFFFFF else 4))
            elif x.op == H.cot_memptr and "vftable" in x.dstr():
                root = strip_casts(x.x)
                if root.op == H.cot_var:
                    target = (root.v.idx, x.m)
            if target is not None and isinstance(env.vars.get(target[0]), Obj):
                obj = env.vars[target[0]]
                obj.vtables[target[1]] = int(value["addr"], 16)
                if target[1] == 0:
                    obj.vtable = int(value["addr"], 16)
                return
        if x.op == H.cot_ptr and strip_casts(x.x).op == H.cot_var:  # *(_DWORD *)str = 0: a buffer prefix
            root = strip_casts(x.x)
            if x.type.is_floating() and cfunc.get_lvars()[root.v.idx].type().is_array():  # `*(float *)sAlgorithm = v`: a float kept in a reused stack slot, read back as `sAlgorithm[0]`
                n = value.get("float", value.get("num")) if isinstance(value, dict) else None
                if n is not None and x.type.get_size() == 4:
                    n = struct.unpack("<f", struct.pack("<f", n))[0]  # the store rounds to float
                env.elems[(root.v.idx, 0)] = {"float": float(n)} if n is not None else None
            return
        # a vtable store in a constructor: this->__vftable = &X::vftable  /  *(_DWORD *)this = &vtable
        base = None
        if x.op == H.cot_memptr and x.m == 0:
            base = strip_casts(x.x)
        elif x.op == H.cot_ptr:
            base = strip_casts(x.x)
        if TRACE and base is not None:
            trace("  store: %s = %s (base %s: %s)" % (x.dstr(), value, base.dstr(), env.vars.get(base.v.idx) if base.op == H.cot_var else "?"))
        if base is not None and base.op == H.cot_var and isinstance(env.vars.get(base.v.idx), Obj) and isinstance(value, dict) and "addr" in value:
            env.vars[base.v.idx].vtable = int(value["addr"], 16)

    def stack_string(self, cfunc, lv, env):
        """A read of a stack slot that lies inside a std::string object built from a literal (MSVC: the buffer / pointer union at +4 of the object)."""
        if not lv.is_stk_var():
            return None
        off = lv.get_stkoff()
        for delta in (0, 4):
            if off - delta in env.strings and env.strings[off - delta] is not None:
                return {"str": env.strings[off - delta]}
        return None

    def eval(self, cfunc, e, env):
        """The value of an expression, or None when not known: {"num"}, {"float"}, {"str"}, {"strs"}, {"addr"} (a code / data address), Obj."""
        if e is None:
            return None
        raw = e
        e = strip_casts(e)
        op = e.op
        if op == H.cot_num:
            n = e.numval()
            return {"num": n - (1 << 64) if n >= (1 << 63) else n}  # numval() is unsigned: -1 is 0xFFFFFFFFFFFFFFFF
        if op == H.cot_fnum:
            return literal(e.dstr())
        if op in (H.cot_memptr, H.cot_memref, H.cot_add, H.cot_ptr, H.cot_ref, H.cot_idx) and (e.type.is_ptr() or e.type.is_array()):
            s = self.string_of(cfunc, e, env)  # `*((char ***)&name._Bx._Ptr + 1)` / `&name._Bx._Buf[4]` / `v9->_Buf`: all read the characters of the string `name`
            if s is not None:
                return {"str": s}
        if op == H.cot_str:
            return {"str": e.string}
        if op == H.cot_obj:
            return self.global_value(e)
        if op == H.cot_var:
            lv = cfunc.get_lvars()[e.v.idx]
            if e.v.idx in env.vars and env.vars[e.v.idx] is not None:
                return env.vars[e.v.idx]
            s = self.stack_string(cfunc, lv, env)
            if s is not None:
                return s
            if (e.v.idx, 0) in env.buffers:
                return {"str": env.buffers[(e.v.idx, 0)]} if env.buffers[(e.v.idx, 0)] is not None else None
            table = self.stack_table(cfunc, e.v.idx, 0, env)
            if table:
                return {"strs": table}
            return None
        if op == H.cot_ref:
            inner = strip_casts(e.x)
            root0 = self.root_var(inner)
            if root0 is not None and inner.op in (H.cot_memptr, H.cot_memref):
                holder = env.vars.get(root0.v.idx) if inner.op == H.cot_memptr else env.objs.get(root0.v.idx)
                if isinstance(holder, Obj) and "__vftable" in inner.dstr():
                    return holder  # `&v0->IDataHandler::__vftable`: the vtable pointer is the first member, the address is the object's
                if isinstance(holder, Obj) and not self.string_of(cfunc, inner, env):
                    return {"fieldref": (holder, re.split(r"->|\.", inner.dstr())[-1])}  # `&this->info`
            if inner.op == H.cot_var:
                s = self.string_of(cfunc, inner, env)
                if s is not None and (inner.v.idx, 0) not in env.buffers:
                    return {"str": s}
                if (inner.v.idx, 0) in env.buffers:
                    return {"str": env.buffers[(inner.v.idx, 0)]} if env.buffers[(inner.v.idx, 0)] is not None else None
                table = self.stack_table(cfunc, inner.v.idx, 0, env)
                if table:
                    return {"strs": table}
                if cfunc.get_lvars()[inner.v.idx].is_stk_var() and not cfunc.get_lvars()[inner.v.idx].type().is_array():
                    return env.objs.setdefault(inner.v.idx, Obj())
                return None
            if inner.op == H.cot_idx and inner.x.op == H.cot_var and inner.y.op == H.cot_num:
                idx, k = inner.x.v.idx, inner.y.numval()
                if (idx, k) in env.buffers:
                    return {"str": env.buffers[(idx, k)]} if env.buffers[(idx, k)] is not None else None
                table = self.stack_table(cfunc, idx, k, env)
                if table:
                    return {"strs": table}
                return None
            if inner.op == H.cot_idx and inner.x.op == H.cot_obj and inner.y.op == H.cot_num:
                if not inner.type.is_ptr():  # `&aXyz[1]`: a pointer into a string constant (Cora's packed "X" "Y" "Z" labels), not an element of a pointer table
                    size = inner.type.get_size()
                    s_ = string_at(inner.x.obj_ea + inner.y.numval() * (size if 0 < size < 16 else 1))
                    return {"str": s_} if s_ is not None else None
                return self.global_table(inner.x.obj_ea, inner.y.numval())
            if inner.op == H.cot_obj:
                if e.type.is_ptr() and e.type.get_pointed_object().is_ptr() and not ida_name.get_name(inner.obj_ea).startswith("??_7"):  # `&off_10006048`: the address of the first pointer of a table of strings
                    table = self.global_table(inner.obj_ea, 0)
                    if table:
                        return table
                return self.global_value(inner)
            if root0 is not None and cfunc.get_lvars()[root0.v.idx].is_stk_var():  # `&r.index`: the address of a stack object handed to a constructor as `this`
                return env.objs.setdefault(root0.v.idx, Obj())
            return None
        if op == H.cot_idx:
            base = strip_casts(e.x)
            k = self.eval(cfunc, e.y, env)
            if base.op == H.cot_var and k is not None and "num" in k:
                key = (base.v.idx, k["num"])
                if key in env.elems:
                    return env.elems[key]
                s = self.stack_string(cfunc, cfunc.get_lvars()[base.v.idx], env)
                if s is not None and k["num"] == 0:
                    return s
                if (base.v.idx, 0) in env.buffers and env.buffers[(base.v.idx, 0)] is not None:
                    text = env.buffers[(base.v.idx, 0)]
                    return {"num": ord(text[k["num"]]) if k["num"] < len(text) else 0}
                return None
            if base.op == H.cot_obj and k is not None and "num" in k and not e.type.is_ptr():  # `sViewDistanceMinMaxValues[v0]`: a number table the plugin never writes
                return self.number_element(base.obj_ea, e.type, k["num"])
            if base.op == H.cot_obj and k is not None and "num" in k:
                p = read_ptr(base.obj_ea + k["num"] * pointer_size())
                s = string_at(p) if p else None
                return {"str": s} if s is not None else None
            return None
        if op == H.cot_ptr:
            inner = strip_casts(e.x)
            if inner.op == H.cot_var:
                if e.type.is_floating() and cfunc.get_lvars()[inner.v.idx].type().is_array():  # `*(float *)sAlgorithm`: the float stored into the reused slot (assign)
                    return env.elems.get((inner.v.idx, 0))
                s = self.stack_string(cfunc, cfunc.get_lvars()[inner.v.idx], env)
                if s is not None:
                    return s
                v = env.vars.get(inner.v.idx)
                if v is not None and "str" in v and e.type.get_size() == 1:
                    pos = v.get("pos", 0)
                    return {"num": ord(v["str"][pos]) if 0 <= pos < len(v["str"]) else 0}
            if inner.op == H.cot_obj and e.type.get_size() == 1:  # `*off_10006098`: the first character of the string a global pointer holds
                v = self.global_value(inner)
                if v is not None and "str" in v:
                    return {"num": ord(v["str"][0]) if v["str"] else 0}
            if inner.op == H.cot_idx and e.type.get_size() == 1:  # `*off_10006090[0]`: the first character of the string a table element points to
                v = self.eval(cfunc, inner, env)
                if isinstance(v, dict) and "str" in v:
                    return {"num": ord(v["str"][0]) if v["str"] else 0}
            return None
        if op in (H.cot_preinc, H.cot_postinc, H.cot_predec, H.cot_postdec):  # `v4 = ++v0` / `x = i++`
            old = self.eval(cfunc, e.x, env)
            self.expr(cfunc, e, env)
            return self.eval(cfunc, e.x, env) if op in (H.cot_preinc, H.cot_predec) else old
        if op == H.cot_tern:
            c = self.truth(self.eval(cfunc, e.x, env))
            a, b = self.eval(cfunc, e.y, env), self.eval(cfunc, e.z, env)
            if c is True:
                return a
            if c is False:
                return b
            return a if a == b else None
        if op == H.cot_call:
            return self.call(cfunc, e, env)
        if op == H.cot_neg or op == H.cot_fneg:
            v = self.eval(cfunc, e.x, env)
            if v is None:
                return None
            return {"num": -v["num"]} if "num" in v else {"float": -v["float"]} if "float" in v else None
        if op == H.cot_lnot:
            t = self.truth(self.eval(cfunc, e.x, env))
            return None if t is None else {"num": 0 if t else 1}
        if op == H.cot_bnot:
            v = self.eval(cfunc, e.x, env)
            return {"num": ~v["num"]} if v is not None and "num" in v else None
        if op in (H.cot_land, H.cot_lor):
            a = self.truth(self.eval(cfunc, e.x, env))
            if op == H.cot_land and a is False or op == H.cot_lor and a is True:
                return {"num": 1 if op == H.cot_lor else 0}
            b = self.truth(self.eval(cfunc, e.y, env))
            if a is None or b is None:
                return None
            return {"num": 1 if (a and b if op == H.cot_land else a or b) else 0}
        binops = {H.cot_add: "+", H.cot_sub: "-", H.cot_mul: "*", H.cot_sdiv: "/", H.cot_udiv: "/", H.cot_smod: "%", H.cot_umod: "%", H.cot_band: "&", H.cot_bor: "|",
                  H.cot_xor: "^", H.cot_shl: "<<", H.cot_sshr: ">>", H.cot_ushr: ">>", H.cot_eq: "==", H.cot_ne: "!=", H.cot_slt: "<", H.cot_ult: "<", H.cot_sle: "<=",
                  H.cot_ule: "<=", H.cot_sgt: ">", H.cot_ugt: ">", H.cot_sge: ">=", H.cot_uge: ">=", H.cot_fadd: "+", H.cot_fsub: "-", H.cot_fmul: "*", H.cot_fdiv: "/"}
        if op in binops:
            a, b = self.eval(cfunc, e.x, env), self.eval(cfunc, e.y, env)
            if a is None or b is None:
                return None
            if op in (H.cot_eq, H.cot_ne) and (isinstance(a, Obj) or isinstance(b, Obj)):  # an object made by `new` is not null
                other = b if isinstance(a, Obj) else a
                if isinstance(other, Obj):
                    same = a is b
                elif "num" in other and other["num"] == 0:
                    same = False
                else:
                    return None
                return {"num": 1 if same == (op == H.cot_eq) else 0}
            if op in (H.cot_eq, H.cot_ne):  # a pointer to a string constant, a table or a code / data address is not null
                for p_, q_ in ((a, b), (b, a)):
                    if any(k in p_ for k in ("str", "strs", "addr")) and "num" in q_ and q_["num"] == 0:
                        return {"num": 1 if op == H.cot_ne else 0}
            if "str" in a and "str" in b and op in (H.cot_eq, H.cot_ne):
                return {"num": 1 if (a["str"] == b["str"]) == (op == H.cot_eq) else 0}
            na, nb = a.get("num", a.get("float")), b.get("num", b.get("float"))
            if na is None or nb is None:
                return None
            sym = binops[op]
            try:
                if sym in ("==", "!=", "<", "<=", ">", ">="):
                    return {"num": 1 if eval("%r %s %r" % (na, sym, nb)) else 0}  # noqa: S307 (numbers only)
                if sym == "/":
                    if nb == 0:
                        return None
                    r = na / nb if isinstance(na, float) or isinstance(nb, float) else int(na / nb)
                elif sym == "%":
                    if nb == 0:
                        return None
                    r = na % nb
                else:
                    r = eval("%r %s %r" % (na, sym, nb))  # noqa: S307
            except Exception:  # noqa: BLE001
                return None
            return {"float": r} if isinstance(r, float) else {"num": r}
        if op == H.cot_sizeof:
            return {"num": e.type.get_size()}
        if op == H.cot_memptr or op == H.cot_memref:
            return None
        parsed = literal(raw.dstr())
        return parsed

    def global_value(self, e):
        nm = ida_name.get_name(e.obj_ea)
        if nm.startswith("??_7") or "vftable" in (ida_name.demangle_name(nm, 0) or ""):
            return {"addr": "%X" % e.obj_ea}
        if e.type.is_ptr():  # a global `char *` variable: its value is the string pointer (or the pointer of a table)
            if (e.obj_ea, 0) in GASSIGN and is_known(GASSIGN[(e.obj_ea, 0)]):
                return GASSIGN[(e.obj_ea, 0)]
            p = read_ptr(e.obj_ea)
            s = string_at(p) if p else None
            if s is not None:
                return {"str": s}
            table = read_table(p) if p else None
            if table:
                return {"strs": table}
        s = string_at(e.obj_ea)
        if s:
            return {"str": s}
        table = self.global_table(e.obj_ea, 0)
        if table:
            return table
        if s == "":
            return {"str": ""}
        p0 = read_ptr(e.obj_ea)  # an object that holds a pointer to a string constant (`off_10004018`)
        s0 = string_at(p0) if p0 else None
        if s0:
            return {"str": s0}
        return {"addr": "%X" % e.obj_ea}

    @staticmethod
    def number_element(ea, elem_type, k):
        """Element k of a global table of numbers (int / float / double), read from the image; None when any instruction writes into the table (a write data
        reference to its first byte or inside it) or an earlier registration assigned it."""
        size = elem_type.get_size()
        if size not in (1, 2, 4, 8) or (ea, k) in GASSIGN:
            return None
        if any(x.type == ida_xref.dr_W for x in idautils.XrefsTo(ea)):
            return None
        head = ea
        while True:  # the table's extent: up to the next named item
            nxt = ida_bytes.next_head(head, ida_ida.inf_get_max_ea())
            if nxt == ida_idaapi.BADADDR or ida_name.get_name(nxt):
                break
            if any(x.type == ida_xref.dr_W for x in idautils.XrefsTo(nxt)):
                return None
            head = nxt
        at = ea + k * size
        if elem_type.is_floating():
            raw = ida_bytes.get_bytes(at, size)
            return {"float": struct.unpack("<f" if size == 4 else "<d", raw)[0]} if raw and size in (4, 8) else None
        raw = ida_bytes.get_bytes(at, size)
        if not raw:
            return None
        return {"num": int.from_bytes(raw, "little", signed=elem_type.is_signed())}

    def global_table(self, ea, k):
        items = []
        for _ in range(256):
            if (ea, k) in GASSIGN:
                v = GASSIGN[(ea, k)]
                if v is None or "str" not in v:
                    break
                items.append(v["str"])
            else:
                p = read_ptr(ea + k * pointer_size())
                s = string_at(p) if p else None
                if s is None:
                    break
                items.append(s)
            k += 1
        return {"strs": items} if items else None

    def stack_table(self, cfunc, idx, k, env):
        """A `const char**` built on the stack: elements k.. of an array variable, or consecutive scalar slots holding string constants."""
        items = []
        while (idx, k) in env.elems and env.elems[(idx, k)] is not None and "str" in env.elems[(idx, k)]:
            items.append(env.elems[(idx, k)]["str"])
            k += 1
        if items:
            return items
        lv = cfunc.get_lvars()[idx]
        if not lv.is_stk_var():
            return None
        off = lv.get_stkoff()
        slots = {}
        for i, other in enumerate(cfunc.get_lvars()):
            if other.is_stk_var() and (i, 0) in env.elems and env.elems[(i, 0)] is not None and "str" in env.elems[(i, 0)]:
                slots[other.get_stkoff()] = env.elems[(i, 0)]["str"]
        while off in slots:
            items.append(slots[off])
            off += pointer_size()
        return items or None

    # ---- calls -----------------------------------------------------------------------------------------------------------
    def call(self, cfunc, e, env):
        target = strip_casts(e.x)
        args = list(e.a)
        if TRACE:
            trace("call %s  [target op %s]" % (e.dstr()[:160], target.opname))
        if target.op == H.cot_helper and args:
            helper = target.helper if hasattr(target, "helper") else ""
            v = self.eval(cfunc, args[0], env)
            if helper in ("LODWORD", "LOWORD", "LOBYTE", "SLODWORD") and isinstance(v, dict):
                if "float" in v:
                    return {"num": struct.unpack("<I", struct.pack("<f", v["float"]))[0]}  # the float's bits, as the decompiler shows an argument passed in an integer slot
                if "num" in v:
                    return {"num": v["num"] & {"LODWORD": 0xFFFFFFFF, "SLODWORD": 0xFFFFFFFF, "LOWORD": 0xFFFF, "LOBYTE": 0xFF}[helper]}
            return None
        if target.op == H.cot_obj:
            ea = target.obj_ea
            name = callee_name(target) or ""
            if ea in self.targets:
                reg = self.targets[ea]
                table_arg = TABLE_ARG.get(reg)
                shift = len(args) - SIGNATURE_ARGS.get(reg, len(args))
                values = []
                for i, a in enumerate(args):
                    v = self.eval(cfunc, a, env)
                    if i - shift == table_arg and (v is None or "strs" not in v):
                        v = self.table_arg(cfunc, a, env) or v
                    values.append(self.as_arg(v, a))
                c = {"call": reg, "args": values, "dynamic": any("expr" in a or "addr" in a for a in values)}
                if not self.certain:
                    c["uncertain"] = True
                self.calls.append(c)
                return None
            raw_name = ida_name.get_name(ea)
            if TRACE:
                trace("   [name=%r raw=%r]" % (name[:80], raw_name[:60]))
            if "getPluginFlags@IDataHandler" in raw_name or "IDataHandler::getPluginFlags" in name:
                return {"num": 5}  # the base class default, DataPoolLib.dll IDataHandler::getPluginFlags 100134C0 (`return 5;`); the Data* plug-ins that override it are interpreted instead
            if "getPluginInfoText@IDataHandler" in raw_name or "IDataHandler::getPluginInfoText" in name:
                return {"str": ""}  # DataPoolLib.dll IDataHandler::getPluginInfoText 100134D0 returns byte_1001B282, the empty string
            if raw_name in ("_getenv", "getenv", "__imp__getenv") or name.endswith("getenv"):
                var = self.eval(cfunc, args[0], env) if args else None
                if isinstance(var, dict) and var.get("str") in UNSET_ENVIRONMENT:
                    return {"num": 0}  # getenv returns NULL: the variable is not set on the units (UNSET_ENVIRONMENT)
                return None  # the process environment is not known statically: a registration that depends on it stays uncertain (the plug-in is reported incomplete)
            base = name.split("(")[0]
            if "operator new" in base or "??2@" in name:  # the demangled name carries the return type: `void * __cdecl operator new(unsigned int)`
                self.last_new = Obj()
                return self.last_new
            short = base.split("::")[-1].split(" ")[-1]
            # std::string / OTC_String temporaries built from a literal
            if re.search(r"basic_string<.*>::basic_string$|^std::string::string$|OTC_String::OTC_String$", base) or (short in ("basic_string", "string", "OTC_String") and len(args) == 2) \
                    or ("??0?$basic_string" in raw_name and len(args) == 2):
                if len(args) >= 2:
                    obj = strip_casts(args[0])
                    text = self.eval(cfunc, args[1], env)
                    off = self.object_offset(cfunc, obj)
                    if off is not None:
                        env.strings[off] = text["str"] if text is not None and "str" in text else None
                return None
            if ("??$?H" in raw_name or raw_name.startswith("??H") or re.search(r"operator\+<char>|operator\+", base)) and len(args) >= 3 and ("basic_string" in name or "std::operator+" in name or "std::string" in name or raw_name.startswith("??H")):
                lhs = self.eval(cfunc, args[1], env)
                rhs = self.eval(cfunc, args[2], env)
                if TRACE:
                    trace('  operator+ lhs=%s rhs=%s' % (lhs, rhs))
                text = None
                if lhs is not None and rhs is not None and isinstance(lhs, dict) and isinstance(rhs, dict) and "str" in lhs and "str" in rhs:
                    text = lhs["str"] + rhs["str"]
                off = self.object_offset(cfunc, args[0])
                if off is not None:
                    env.strings[off] = text
                return {"str": text} if text is not None else None
            if ("??4?$basic_string" in raw_name or short == "operator=" and ("basic_string" in name or "string" in name)) and len(args) == 2:
                src = self.eval(cfunc, args[1], env)
                text = src["str"] if isinstance(src, dict) and "str" in src else None
                dst = self.eval(cfunc, args[0], env)
                if isinstance(dst, dict) and "fieldref" in dst:
                    dst["fieldref"][0].fields[dst["fieldref"][1]] = text
                else:
                    off = self.object_offset(cfunc, args[0])
                    if off is not None:
                        env.strings[off] = text
                return None
            if short in ("c_str", "data", "_Myptr") and args:
                obj = strip_casts(args[0])
                off = self.object_offset(cfunc, obj)
                if off is not None and off in env.strings and env.strings[off] is not None:
                    return {"str": env.strings[off]}
                return None
            if short in ("sprintf", "sprintf_s", "_snprintf", "snprintf", "_snprintf_s", "wsprintfA", "wsprintf") and len(args) >= 2:
                fmt_at = 1
                if short in ("sprintf_s", "_snprintf", "snprintf", "_snprintf_s") and len(args) >= 3 and strip_casts(args[1]).op == H.cot_num:
                    fmt_at = 2 if short != "_snprintf_s" else 3
                fmt = self.eval(cfunc, args[fmt_at], env)
                vals = [self.eval(cfunc, a, env) for a in args[fmt_at + 1:]]
                self.write_buffer(cfunc, args[0], c_format(fmt["str"], vals) if fmt is not None and "str" in fmt else None, env)
                return None
            if short in ("strcpy", "strcpy_s", "lstrcpyA", "lstrcpy") and len(args) >= 2:
                src = self.eval(cfunc, args[-1], env)
                self.write_buffer(cfunc, args[0], src["str"] if src is not None and "str" in src else None, env)
                return None
            if short in ("strcat", "strcat_s", "lstrcatA", "lstrcat") and len(args) >= 2:
                src = self.eval(cfunc, args[-1], env)
                cur = self.read_buffer(cfunc, args[0], env)
                self.write_buffer(cfunc, args[0], (cur + src["str"]) if cur is not None and src is not None and "str" in src else None, env)
                return None
            if short in ("strlen", "lstrlenA"):
                v = self.eval(cfunc, args[0], env) if args else None
                return {"num": len(v["str"])} if v is not None and "str" in v else None
            if ea in self.reg_funcs or short in ("CreateDataHandler",) or self.is_local(ea):
                if ea in self.visited and self.depth > 3:
                    return None
                bindings = [self.eval(cfunc, a, env) for a in args]
                return self.run(ea, bindings)
            return None
        # a virtual call: target is `obj->vtbl->slot` (memptr chain) or `*(fn **)(*(_DWORD *)obj + k)`
        slot_target = self.resolve_virtual(cfunc, target, env)
        if slot_target is not None:
            bindings = [self.eval(cfunc, a, env) for a in args]
            return self.run(slot_target, bindings)
        return None

    def is_local(self, ea):
        f = ida_funcs.get_func(ea)
        return f is not None and f.start_ea == ea and not ida_name.get_name(ea).startswith("__imp_")

    @staticmethod
    def root_var(e):
        """The local variable an address / member expression (`&name._Bx._Ptr + 1`, `name._Bx`, `*name`) is built on, or None."""
        e = strip_casts(e)
        for _ in range(12):
            if e.op == H.cot_var:
                return e
            if e.op in (H.cot_ref, H.cot_ptr, H.cot_memref, H.cot_memptr, H.cot_idx, H.cot_add, H.cot_sub):
                e = strip_casts(e.x)
                continue
            return None
        return None

    def object_offset(self, cfunc, obj):
        root = self.root_var(obj)
        if root is not None:
            lv = cfunc.get_lvars()[root.v.idx]
            return lv.get_stkoff() if lv.is_stk_var() else None
        return None

    def string_of(self, cfunc, e, env):
        """The text of a std::string object an expression is rooted at (a stack object built from a literal / operator+, or an argument bound to a string)."""
        root = self.root_var(e)
        if root is None:
            return None
        v = env.vars.get(root.v.idx)
        if isinstance(v, dict) and "str" in v:
            return v["str"]
        member = re.split(r"->|\.", e.dstr().replace("&", "").replace("*", "").strip("() "))
        obj = env.objs.get(root.v.idx) if isinstance(env.objs.get(root.v.idx), Obj) else (v if isinstance(v, Obj) else None)
        if obj is not None:  # `r.info._Bx...`: a std::string member of an object a constructor filled
            for part in member[1:]:
                if part in obj.fields:
                    return obj.fields[part]
        lv = cfunc.get_lvars()[root.v.idx]
        if lv.is_stk_var() and env.strings.get(lv.get_stkoff()) is not None:
            return env.strings[lv.get_stkoff()]
        return None

    def buffer_key(self, cfunc, a):
        a = strip_casts(a)
        if a.op == H.cot_ref:
            inner = strip_casts(a.x)
            if inner.op == H.cot_var:
                return (inner.v.idx, 0)
            if inner.op == H.cot_idx and inner.x.op == H.cot_var and inner.y.op == H.cot_num:
                return (inner.x.v.idx, inner.y.numval())
        if a.op == H.cot_var:
            return (a.v.idx, 0)
        return None

    def write_buffer(self, cfunc, a, text, env):
        key = self.buffer_key(cfunc, a)
        if key is not None:
            env.buffers[key] = text

    def read_buffer(self, cfunc, a, env):
        key = self.buffer_key(cfunc, a)
        return env.buffers.get(key) if key is not None else None

    def table_arg(self, cfunc, a, env):
        v = self.eval(cfunc, a, env)
        if v is not None and "strs" in v:
            return v
        inner = strip_casts(a)
        if inner.op == H.cot_obj:  # a global array of string pointers (`case_options`)
            return self.global_table(inner.obj_ea, 0)
        if inner.op == H.cot_ref:
            inner = strip_casts(inner.x)
        if inner.op == H.cot_var:
            t = self.stack_table(cfunc, inner.v.idx, 0, env)
            return {"strs": t} if t else None
        return None

    def resolve_virtual(self, cfunc, target, env):
        """`obj->method` through the vtable of an object whose constructor ran here: the slot's function address."""
        t = target
        slot = None
        base = None
        if t.op == H.cot_memptr:
            slot = t.m
            inner = strip_casts(t.x)
            if inner.op == H.cot_memptr and inner.m == 0:
                base = strip_casts(inner.x)
            elif inner.op == H.cot_ptr:
                base = strip_casts(inner.x)
            elif inner.op == H.cot_var:
                base = inner  # obj->vfunc(obj) where the type's first member is the vtable pointer
        elif t.op == H.cot_ptr:
            inner = strip_casts(t.x)
            if inner.op == H.cot_add and inner.y.op == H.cot_num:
                slot = inner.y.numval()
                vt = strip_casts(inner.x)
                if vt.op == H.cot_ptr:
                    base = strip_casts(vt.x)
            elif inner.op == H.cot_ptr:
                slot = 0
                base = strip_casts(inner.x)
        if TRACE:
            trace("  virtual: target op %s base %s slot %s obj %s" % (t.opname, base.dstr() if base is not None else None, slot,
                                                                   env.vars.get(base.v.idx) if base is not None and base.op == H.cot_var else None))
        if base is None or base.op != H.cot_var or slot is None:
            return None
        obj = env.vars.get(base.v.idx)
        if not isinstance(obj, Obj) or obj.vtable is None:
            return None
        fea = read_ptr(obj.vtable + slot)
        if TRACE:
            trace("  virtual: vtable %X slot %d -> %X" % (obj.vtable, slot, fea))
        return fea if ida_funcs.get_func(fea) is not None else None

    @staticmethod
    def as_arg(v, a):
        if isinstance(v, Obj):
            return {"expr": a.dstr()}
        if v is None:
            return {"expr": a.dstr()}
        return v


for path in sys.argv[2:]:
    entry = {"calls": [], "error": None}
    results[path] = entry
    try:
        rc = idapro.open_database(path, run_auto_analysis=True)
        if rc != 0:
            entry["error"] = "open failed %s" % rc
            continue
        targets, exports = {}, {}
        for ea, n in idautils.Names():
            found = re.search(r"ev(?:Register|Hide)\w*", n)  # `__imp__evRegisterParameterFloat`, `_evRegisterParameterFloat@20`, thunks
            if found:
                targets[ea] = found.group(0)
            if re.match(r"_?PLUGIN_[A-Z_]+$", n):
                exports[n.lstrip("_")] = ea
        ida_sdk_types.apply_all(targets)  # the SDK prototypes, before the first decompile
        # functions that (transitively) call a registration function: the helpers a registration is split into
        reg_funcs = set()
        frontier = set()
        for ea in targets:
            for x in idautils.XrefsTo(ea):
                f = ida_funcs.get_func(x.frm)
                if f and not indexed_reference(x.frm, ea):
                    frontier.add(f.start_ea)
        reg_funcs |= frontier
        for _ in range(3):
            nxt = set()
            for fea in frontier:
                for x in idautils.XrefsTo(fea):
                    f = ida_funcs.get_func(x.frm)
                    if f and f.start_ea not in reg_funcs:
                        nxt.add(f.start_ea)
            reg_funcs |= nxt
            frontier = nxt
        reg_funcs -= set(targets)  # the SDK stubs the plugin links in (named like the import) only forward their arguments
        GASSIGN.clear()
        STATICS.clear()
        CFUNCS.clear()
        interp = Interp(targets, reg_funcs, entry["calls"], exports)
        # first pass: run-time assignments to global tables, wherever they are made (`sOverlayMode[3] = "Scaling";` in a function that registers nothing)
        for fea in sorted(reg_funcs):
            try:
                cf = interp.cfunc(fea)
            except Exception:  # noqa: BLE001
                continue

            class Collect(H.ctree_visitor_t):
                def __init__(self):
                    H.ctree_visitor_t.__init__(self, H.CV_FAST)

                def visit_expr(self, ex):
                    if ex.op == H.cot_asg:
                        x, y = ex.x, strip_casts(ex.y)
                        val = {"num": y.numval()} if y.op == H.cot_num else {"str": y.string} if y.op == H.cot_str else ({"str": string_at(y.obj_ea)} if y.op == H.cot_obj and string_at(y.obj_ea) else None)
                        if val is not None and x.op == H.cot_idx and x.x.op == H.cot_obj and x.y.op == H.cot_num:
                            GASSIGN[(x.x.obj_ea, x.y.numval())] = val
                    return 0

            Collect().apply_to(cf.body, None)
        done = set()
        for root in ("PLUGIN_INIT_EX", "PLUGIN_INIT", "PLUGIN_INIT_FUNCTION", "PLUGIN_NEW_GEOM"):
            ea = exports.get(root)
            if ea and ea in reg_funcs and ea not in done:
                interp.certain = True
                interp.run(ea)
                done.add(ea)
        # registration functions nobody reaches from the exports: appended, flagged
        called = set()  # helpers: called from another function of the set (they are expanded where they are called)
        for fea in reg_funcs:
            for x in idautils.XrefsTo(fea):
                f = ida_funcs.get_func(x.frm)
                if f and f.start_ea in reg_funcs and f.start_ea != fea:
                    called.add(fea)
        for fea in sorted(reg_funcs):
            if fea in done or fea in interp.visited or fea in called:
                continue
            before = len(entry["calls"])
            interp.certain = True
            interp.run(fea)
            fresh = entry["calls"][before:]
            # A registration helper no entry point reaches (a statically linked library's wrapper, a destructor) runs here with unknown arguments: what it registers with an
            # argument that is not a constant is not part of this plug-in's registration; it is dropped and counted, never guessed.
            kept = []  # nothing: a function outside the entry points' call graph is not part of the registration (its evHideParameter / evRegisterUserData would corrupt the real list)
            entry["dropped_unreached"] = entry.get("dropped_unreached", 0) + len(fresh) - len(kept)
            entry["calls"][before:] = kept
            for c in kept:
                c["unordered"] = True
        entry["statics"] = dict(STATICS)
        idapro.close_database(False)
    except Budget:
        entry["calls"].append({"func": "budget", "decompile_failed": "interpreter step budget exceeded (%d statements)" % STEP_BUDGET})
        try:
            idapro.close_database(False)
        except Exception:  # noqa: BLE001
            pass
    except Exception as ex:  # noqa: BLE001
        entry["error"] = repr(ex)
        try:
            idapro.close_database(False)  # an open database makes every following open_database fail with -1
        except Exception:  # noqa: BLE001
            pass

with open(out_path, "w", encoding="utf-8") as f:
    json.dump(results, f, indent=1)
