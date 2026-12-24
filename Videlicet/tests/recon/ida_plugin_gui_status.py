"""Extract the GUI state rules of plugins: what PLUGIN_GUI_STATUS does with evSendGuiStatus / evSendGuiParameterShow (idalib, on COPIES of the .evp files).

usage: python ida_plugin_gui_status.py <out.json> <plugin.evp> [...]

viz.exe calls the plugin's PLUGIN_GUI_STATUS(data) before every Plugin::command (00607C60), and evSendGuiStatus 00606D20 / evSendGuiParameterShow 00606FB0
set the enabled / shown byte of the first parameter of that name. The decompiled PLUGIN_GUI_STATUS is turned into an ordered list of rules
{"kind": "status" | "show", "name": <parameter>, "state": <expr>, "cond": <expr or "">} where the expressions read the plugin data block by byte offset
(`(i off)` int, `(f off)` float, `(s off)` the char* of a string parameter, `(b off)` a byte) and use the C operators and strcmp / stricmp / strncmp / strlen /
atoi / atof; `cond` is the conjunction of the enclosing if / switch conditions. Helpers of the plugin that receive the data pointer are expanded in place.
A function that reads anything else (a C++ object, a global, an SDK call, a loop) makes the file "unsupported" with the reason: nothing is guessed.
"""
import json
import os
import sys

import idapro

idapro.enable_console_messages(False)
out_path = sys.argv[1]
if len(sys.argv) > 3 and sys.argv[2] == "--statics":  # usage: ida_plugin_gui_status.py <out.json> [--statics <registration json>] <plugin.evp>...
    _reg = json.load(open(sys.argv[3], encoding="utf-8"))
    sys.argv = sys.argv[:2] + sys.argv[4:]
    _STATIC_BY_FILE = {k.replace("\\", "/").split("/")[-1].lower(): v.get("statics", {}) for k, v in _reg.items()}
else:
    _STATIC_BY_FILE = {}
results = {}
STATIC_VALUES = {}  # "global.member" -> constant, from the registration scan (--statics)

import ida_bytes
import ida_funcs
import ida_hexrays
import ida_idaapi
import ida_name
import idautils

ida_hexrays.init_hexrays_plugin()
H = ida_hexrays

ALLOWED_CALLS = {"strcmp": "strcmp", "_stricmp": "stricmp", "stricmp": "stricmp", "_strcmpi": "stricmp", "strcmpi": "stricmp", "strncmp": "strncmp",
                 "_strnicmp": "strnicmp", "strnicmp": "strnicmp", "strlen": "strlen", "atoi": "atoi", "atof": "atof", "abs": "abs", "fabs": "fabs"}
BINOPS = {H.cot_eq: "==", H.cot_ne: "!=", H.cot_sge: ">=", H.cot_uge: ">=", H.cot_sle: "<=", H.cot_ule: "<=", H.cot_sgt: ">", H.cot_ugt: ">", H.cot_slt: "<",
          H.cot_ult: "<", H.cot_land: "&&", H.cot_lor: "||", H.cot_add: "+", H.cot_sub: "-", H.cot_mul: "*", H.cot_sdiv: "/", H.cot_udiv: "/", H.cot_smod: "%",
          H.cot_umod: "%", H.cot_band: "&", H.cot_bor: "|", H.cot_xor: "^", H.cot_fadd: "+", H.cot_fsub: "-", H.cot_fmul: "*", H.cot_fdiv: "/"}


class Unsupported(Exception):
    pass


def read_ptr(ea):
    import ida_ida
    return ida_bytes.get_qword(ea) if ida_ida.inf_is_64bit() else ida_bytes.get_dword(ea)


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


def quote(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n").replace("\t", "\\t") + '"'


def strip_casts(e):
    while e.op == H.cot_cast:
        e = e.x
    return e


def callee_name(e):
    """The plain name of a called function (import thunks and `_name` / `__imp__name` spellings reduced)."""
    if e.op != H.cot_obj:
        return None
    name = ida_name.get_name(e.obj_ea)
    for prefix in ("__imp__", "__imp_", "j__", "j_", "_"):
        if name.startswith(prefix):
            name = name[len(prefix):]
    return name.split("@")[0]


def conj_all(guards):
    """`(&& a (&& b c))` for a list of rule expressions (`#1` when empty)."""
    if not guards:
        return "#1"
    expr = guards[-1]
    for g in reversed(guards[:-1]):
        expr = "(&& %s %s)" % (g, expr)
    return expr


class Converter:
    """Turns ctree expressions of one function into the rule expression language. `data` is the lvar index of the data pointer; `env` maps lvar
    indexes to expressions assigned earlier (aliases of the data pointer are `None` entries of `aliases`)."""

    def __init__(self, cfunc, data_idx, aliases, env, imports, ex=None):
        self.cfunc, self.data_idx, self.aliases, self.env, self.imports, self.ex = cfunc, data_idx, aliases, env, imports, ex

    def is_data(self, e):
        e = strip_casts(e)
        return e.op == H.cot_var and (e.v.idx == self.data_idx or e.v.idx in self.aliases)

    def field_kind(self, t):
        if t.is_floating():
            return "f"
        size = t.get_size()
        if t.is_ptr():
            return "s"
        if size == 1:
            return "b"
        return "i"

    def address(self, e):
        """The byte offset inside the data block of an lvalue (`data->a`, `data->a.b`, `data->arr[2]`, `(*data).x`), or None."""
        e = strip_casts(e)
        if e.op == H.cot_memptr:
            if self.is_data(e.x):
                return e.m
            return None
        if e.op == H.cot_memref:
            base = self.address(e.x)
            return None if base is None else base + e.m
        if e.op == H.cot_ptr and self.is_data(e.x):
            return 0
        if e.op == H.cot_idx and e.y.op == H.cot_num:
            base = self.address(e.x)
            if base is None:
                return None
            size = e.type.get_size()
            if size <= 0 or size >= 0x7FFFFFFF:
                return None
            return base + e.y.numval() * size
        return None

    def field(self, e):
        """`*(T *)(data + off)`, `data->member`, `data->a.b`, `((T *)data)[k]`: (kind, offset) or None."""
        e = strip_casts(e)
        if e.op in (H.cot_memptr, H.cot_memref) or (e.op == H.cot_idx and e.x.op in (H.cot_memptr, H.cot_memref)):
            off = self.address(e)
            if off is not None:
                return self.field_kind(e.type), off
        if e.op == H.cot_ptr:
            inner = strip_casts(e.x)
            if inner.op == H.cot_ref and strip_casts(inner.x).op == H.cot_idx and self.is_data(strip_casts(inner.x).x):  # `*(_DWORD *)&dataptr[trio_loadable.offset_]`
                index = strip_casts(strip_casts(inner.x).y)
                value = self.static_value(index)
                if value is not None:
                    return self.field_kind(e.type), value * max(1, strip_casts(inner.x).type.get_size() if 0 < strip_casts(inner.x).type.get_size() < 0x7FFFFFFF else 1)
            if self.is_data(inner):
                return self.field_kind(e.type), 0
            if inner.op in (H.cot_add, H.cot_sub) and self.is_data(inner.x) and inner.y.op == H.cot_num:
                scale = 1
                xt = inner.x.type
                if xt.is_ptr():
                    pointed = xt.get_pointed_object()
                    if 0 < pointed.get_size() < 0x7FFFFFFF:
                        scale = pointed.get_size()
                off = inner.y.numval() * scale
                return self.field_kind(e.type), off if inner.op == H.cot_add else -off
        if e.op == H.cot_idx and self.is_data(e.x) and e.y.op == H.cot_num:
            xt = strip_casts(e.x).type
            scale = xt.get_pointed_object().get_size() if xt.is_ptr() else 4
            return self.field_kind(e.type), e.y.numval() * scale
        if e.op == H.cot_idx and e.y.op == H.cot_num:  # `userData[k]`: the plug-in's own parameters follow the DP_PLUGIN_DATA header (handler->userData = &dataptr[1])
            base = self.userdata_base(e.x)
            size = e.type.get_size()
            if base is not None and 0 < size < 0x7FFFFFFF:
                return self.field_kind(e.type), base + e.y.numval() * size
        if e.op == H.cot_ptr:
            base = self.userdata_base(e.x)
            if base is not None:
                return self.field_kind(e.type), base
        return None

    def static_value(self, e):
        """The constant a `global.member` expression holds after PLUGIN_INIT ran (the registration scan's `statics`), or a plain number."""
        e = strip_casts(e)
        if e.op == H.cot_num:
            return e.numval()
        if e.op in (H.cot_memref, H.cot_memptr) and strip_casts(e.x).op == H.cot_obj:
            key = ida_name.get_name(strip_casts(e.x).obj_ea) + "." + e.dstr().split(".")[-1].split("->")[-1]
            return STATIC_VALUES.get(key)
        return None

    def userdata_base(self, e):
        """The data-block offset a pointer expression holds when it is `this->userData` of the handler method being walked, or a local assigned from it."""
        e = strip_casts(e)
        if e.op == H.cot_var and ("base", e.v.idx) in self.env:
            return self.env[("base", e.v.idx)]
        if e.op in (H.cot_memptr, H.cot_memref) and self.ex is not None and self.ex.userdata is not None and re.split(r'->|\.', e.dstr())[-1] == self.ex.userdata[0]:
            root = strip_casts(e.x)
            while root.op in (H.cot_memptr, H.cot_memref):  # `this->vizPluginData.userData`
                root = strip_casts(root.x)
            if root.op == H.cot_var and root.v.idx == self.ex.cur_this:
                return self.ex.userdata[1]
        return None

    def convert(self, e):
        raw = e
        e = strip_casts(e)
        if e.op == H.cot_num:
            return "#%d" % e.numval()
        if e.op == H.cot_fnum:
            text = e.dstr().rstrip("fF")
            try:
                return "%%%r" % float(text)
            except ValueError:
                raise Unsupported("float literal " + e.dstr())
        if e.op == H.cot_str:
            return quote(e.string)
        if e.op == H.cot_obj:
            symbol = ida_name.get_name(e.obj_ea)
            s = read_cstring(e.obj_ea)
            if s is not None and e.type.is_ptr() and not e.type.get_pointed_object().is_floating() and e.type.get_pointed_object().get_size() == 1:
                return quote(s)
            if e.type.is_array() and s is not None:
                return quote(s)
            if "b_EnableOnTheFlyDPFile@DataObject" in symbol:
                # DataObject/DataArray/DataTable PLUGIN_GUI_STATUS -> PDataObject::onGuiStatus 100013B0:
                # evSendGuiParameterShow("TypeStr", DataObject::b_EnableOnTheFlyDPFile). The DataPoolLib global starts false and is only set
                # by the DataDevice plug-in's EnableOnTheFly parameter (evRegisterParameterBool default 0, changed callback).
                if self.ex is not None:
                    self.ex.assumptions.add("DataObject::b_EnableOnTheFlyDPFile is false (DataDevice EnableOnTheFly default 0)")
                return "#0"
            raise Unsupported("global %s" % symbol)
        f = self.field(e)
        if f is not None and f[0] == "s" and re.split(r"->|\.", e.dstr())[-1] == "handler":
            # `dataptr->handler != nullptr`: initFunction 10001960 (DataAlpha; the same in every Data* plug-in) stores CreateDataHandler()'s result there, and the plug-in is
            # initialised before an editor can address it. An assumption, recorded for the catalog.
            if self.ex is not None:
                self.ex.assumptions.add("the data handler exists (dataptr->handler != nullptr)")
            return "#1"
        if f is not None:
            if (f[1] in self.imports or -1 in self.imports) and self.ex is not None:
                guards = self.imports.get(f[1], []) + self.imports.get(-1, [])
                if None in guards or not guards:
                    raise Unsupported("reads data offset %d, which a skipped helper writes (unconditionally or under a condition that is not expressible)" % f[1])
                for g in guards:
                    if "(! %s)" % g not in self.ex.used_guards:
                        self.ex.used_guards.append("(! %s)" % g)
            if ("field", f[1]) in self.env:  # written earlier in PLUGIN_GUI_STATUS itself
                if self.env[("field", f[1])] is None:
                    raise Unsupported("reads a field written on one path (offset %d)" % f[1])
                return self.env[("field", f[1])]
            return "(%s %d)" % f
        if e.op == H.cot_var:
            if e.v.idx in self.env:
                return self.env[e.v.idx]
            raise Unsupported("variable %s%s" % (self.cfunc.get_lvars()[e.v.idx].name, (" (" + self.ex.why.get(e.v.idx, "") + self.ex.why.get(("dbg", e.v.idx), "") + ")") if self.ex is not None else ""))
        if e.op in BINOPS:
            return "(%s %s %s)" % (BINOPS[e.op], self.convert(e.x), self.convert(e.y))
        if e.op == H.cot_lnot:
            return "(! %s)" % self.convert(e.x)
        if e.op == H.cot_neg or e.op == H.cot_fneg:
            return "(- #0 %s)" % self.convert(e.x)
        if e.op == H.cot_bnot:
            return "(~ %s)" % self.convert(e.x)
        if e.op == H.cot_tern:
            return "(?: %s %s %s)" % (self.convert(e.x), self.convert(e.y), self.convert(e.z))
        if e.op == H.cot_ptr:  # *s of a string expression: its first character
            inner = strip_casts(e.x)
            if inner.op == H.cot_idx:
                return "(sc %s %s)" % (self.convert(inner.x), self.convert(inner.y))
            if inner.op in (H.cot_add,) and inner.y.op == H.cot_num:
                return "(sc %s #%d)" % (self.convert(inner.x), inner.y.numval())
            return "(sc %s #0)" % self.convert(inner)
        if e.op == H.cot_idx:
            return "(sc %s %s)" % (self.convert(e.x), self.convert(e.y))
        if e.op == H.cot_call:
            name = callee_name(e.x)
            if name in ALLOWED_CALLS:
                return "(%s %s)" % (ALLOWED_CALLS[name], " ".join(self.convert(a) for a in e.a))
            raise Unsupported("call %s" % (name or e.x.dstr()))
        if e.op == H.cot_sizeof:
            return "#%d" % e.type.get_size()
        raise Unsupported("expression %s" % raw.dstr())


class Extractor:
    def __init__(self, targets, imports, local_funcs, gui_funcs=frozenset(), handler_vtable=None):
        self.targets, self.imports, self.local_funcs = targets, imports, local_funcs
        self.gui_funcs, self.handler_vtable = gui_funcs, handler_vtable
        self.userdata = None  # (offset of the userData member in the handler object, data-block offset it is set to): `dataptr->handler->userData = &dataptr[1]`
        self.cur_this = -1    # the lvar index of `this` in the handler method being walked
        self.why = {}         # lvar index -> why the expression assigned to it could not be converted
        self.tainted = imports  # {offset: [guards]}: what skipped helpers write, with the conditions of the writes (a rule that reads one holds only while no guard does)
        self.used_guards = []
        self.assumptions = set()
        self.rules, self.reads, self.depth = [], set(), 0

    def expand(self, fea, data_idx, aliases, cond):
        if self.depth > 3:
            raise Unsupported("helper nesting")
        try:
            cfunc = H.decompile(fea)
        except Exception as ex:  # noqa: BLE001
            raise Unsupported("decompile %X: %s" % (fea, ex))
        if cfunc is None:
            raise Unsupported("decompile %X failed" % fea)
        self.depth += 1
        try:
            self.block(cfunc, cfunc.body.cblock, data_idx, set(aliases), {}, cond)
        finally:
            self.depth -= 1

    @staticmethod
    def conj(a, b):
        return b if a == "" else a if b == "" else "(&& %s %s)" % (a, b)

    def block(self, cfunc, cblock, data_idx, aliases, env, cond):
        """Walks the statements of a block in order; returns True when the block always leaves the function (return)."""
        for ins in cblock:
            if self.stmt(cfunc, ins, data_idx, aliases, env, cond):
                return True
        return False

    def stmt(self, cfunc, ins, data_idx, aliases, env, cond):
        op = ins.op
        conv = Converter(cfunc, data_idx, aliases, env, self.imports, self)
        if op == H.cit_block:
            return self.block(cfunc, ins.cblock, data_idx, aliases, env, cond)
        if op == H.cit_expr:
            self.expr_stmt(cfunc, ins.cexpr, data_idx, aliases, env, cond, conv)
            return False
        if op == H.cit_return:
            if ins.creturn.expr is not None and ins.creturn.expr.op != H.cot_empty:  # `return evSendGuiParameterShow(...)`
                self.expr_stmt(cfunc, ins.creturn.expr, data_idx, aliases, env, cond, conv)
            return True
        if op == H.cit_empty:
            return False
        if op == H.cit_if:
            c = conv.convert(ins.cif.expr)
            then_env, else_env = dict(env), dict(env)
            then_exits = self.stmt(cfunc, ins.cif.ithen, data_idx, aliases, then_env, self.conj(cond, c))
            else_exits = False
            if ins.cif.ielse is not None:
                else_exits = self.stmt(cfunc, ins.cif.ielse, data_idx, aliases, else_env, self.conj(cond, "(! %s)" % c))
            if then_exits and not else_exits:
                env.clear()
                env.update(else_env if ins.cif.ielse is not None else {k: v for k, v in env.items()})
                self.narrow(ins, "(! %s)" % c)
                return False
            if else_exits and not then_exits:
                env.clear()
                env.update(then_env)
                self.narrow(ins, c)
                return False
            if then_exits and else_exits:
                return True
            for k in set(env) | set(then_env) | set(else_env):  # a variable or field assigned differently on the two paths is unknown afterwards
                if then_env.get(k) != else_env.get(k) or k not in then_env or then_env.get(k) is None:
                    if isinstance(k, tuple):
                        env[k] = None
                    else:
                        env.pop(k, None)
                elif k not in env:
                    env[k] = then_env[k]
            return False
        if op == H.cit_switch:
            sw = ins.cswitch
            subject = conv.convert(sw.expr)
            taken = []
            for case in sw.cases:
                values = list(case.values)
                if values:
                    c = " ".join("(== %s #%d)" % (subject, v) for v in values)
                    c = c if len(values) == 1 else "(|| %s)" % c if len(values) == 2 else None
                    if c is None:
                        c = "(|| %s)" % " ".join("(== %s #%d)" % (subject, v) for v in values)
                    taken.append(c)
                else:
                    c = "(! (|| %s))" % " ".join(taken) if len(taken) > 1 else ("(! %s)" % taken[0] if taken else "")
                if not self.block(cfunc, case.cblock, data_idx, aliases, dict(env), self.conj(cond, c)):
                    pass  # a case that falls through / breaks: the rules it emits are under its own condition
            env.clear()
            return False
        if op in (H.cit_for, H.cit_while, H.cit_do):
            raise Unsupported("loop")
        if op == H.cit_goto:
            raise Unsupported("goto")
        if op == H.cit_break or op == H.cit_continue:
            return False
        raise Unsupported("statement %s" % ins.opname)

    def narrow(self, ins, cond):
        """A branch that returns: the statements after the if are under the other condition. Recorded on the pending condition of the enclosing block."""
        self.pending_narrow = getattr(self, "pending_narrow", "")
        self.pending_narrow = self.conj(self.pending_narrow, cond)

    def expr_stmt(self, cfunc, e, data_idx, aliases, env, cond, conv):
        e = strip_casts(e)
        if e.op == H.cot_asg:
            x, y = e.x, strip_casts(e.y)
            if x.op == H.cot_var:
                if conv.is_data(y):
                    aliases.add(x.v.idx)
                    env.pop(x.v.idx, None)
                    return
                base = conv.userdata_base(y)
                if base is None and y.op in (H.cot_memptr, H.cot_memref):
                    self.why[("dbg", x.v.idx)] = "cur_this %s root %s ud %s" % (self.cur_this, strip_casts(y.x).opname + str(getattr(strip_casts(y.x).v, "idx", "?") if strip_casts(y.x).op == H.cot_var else ""), self.userdata)
                if base is not None:  # `userData = this->userData`
                    env[("base", x.v.idx)] = base
                    return
                try:
                    env[x.v.idx] = conv.convert(e.y)
                except Unsupported as why:
                    env.pop(x.v.idx, None)
                    aliases.discard(x.v.idx)
                    self.why[x.v.idx] = str(why)  # reported if a rule reads the variable
                return
            f = conv.field(x)
            if f is not None:  # a working field computed by PLUGIN_GUI_STATUS: later reads use the expression
                try:
                    env[("field", f[1])] = conv.convert(e.y)
                except Unsupported:
                    env[("field", f[1])] = None
                return
            lhs = strip_casts(x)
            chain, depth = lhs, 0
            while chain.op in (H.cot_memptr, H.cot_memref) and depth < 6:
                chain = strip_casts(chain.x)
                depth += 1
            if depth >= 2 and conv.is_data(chain):
                ref = strip_casts(e.y)  # `... = &dataptr[k]`: the block the handler's userData points to (DP_PLUGIN_DATA is one element)
                if ref.op == H.cot_ref and strip_casts(ref.x).op == H.cot_idx and strip_casts(ref.x).y.op == H.cot_num and lhs.opname:
                    elt = strip_casts(ref.x).type.get_size()
                    self.userdata = (re.split(r'->|\.', lhs.dstr())[-1], strip_casts(ref.x).y.numval() * elt)  # the member's name: the offset differs between the sub-object and the class that inherits it
                return  # `dataptr->handler->userData = ...`: a field of the object the data block points to, never read by a rule (Converter refuses such reads)
            raise Unsupported("assignment %s (ops %s %s)" % (e.dstr(), lhs.opname, strip_casts(lhs.x).opname))
        if e.op == H.cot_call:
            name = callee_name(e.x)
            if name in ("evSendGuiStatus", "evSendGuiParameterShow"):
                if len(e.a) != 2:
                    raise Unsupported("%s with %d arguments" % (name, len(e.a)))
                pname = conv.convert(e.a[0])
                if not pname.startswith('"'):
                    raise Unsupported("%s with a computed name" % name)
                self.rules.append({"kind": "status" if name == "evSendGuiStatus" else "show", "name": json.loads(pname), "state": conv.convert(e.a[1]), "cond": cond, "valid": self.valid_expr()})
                return
            if name in ALLOWED_CALLS:
                return
            if name and "onGuiStatus@IDataHandler" in ida_name.get_name(e.x.obj_ea) if e.x.op == H.cot_obj else False:
                return  # DataPoolLib.dll IDataHandler::onGuiStatus 100036B0 is an empty function
            if name and "checkStatus" in name:
                # DataObject/DataArray/DataTable PLUGIN_GUI_STATUS call checkStatus 10002820 before the rules. It runs initFunction only when magic is 1 or 2;
                # PLUGIN_INIT already ran initFunction (magic = 9473) and no later code resets it, so at GUI status time the helper changes nothing.
                return
            if e.x.op == H.cot_obj and e.x.obj_ea in self.local_funcs:
                # a helper of the plugin: expanded when it gets the data pointer (or an alias) as its only non-constant argument
                data_arg = None
                this_arg = None
                for i, a in enumerate(e.a):
                    if conv.is_data(a):
                        data_arg = i
                    elif strip_casts(a).op == H.cot_var and strip_casts(a).v.idx == self.cur_this:
                        this_arg = i
                    elif strip_casts(a).op == H.cot_ref and strip_casts(strip_casts(a).x).op == H.cot_var:
                        pass  # the address of a local object (a scratch structure the helper fills): it cannot reach the data block
                    elif strip_casts(a).op not in (H.cot_num, H.cot_str, H.cot_obj):
                        raise Unsupported("helper %s with a computed argument" % name)
                if e.x.obj_ea not in self.gui_funcs:  # reaches neither GUI call: no rule; the fields it writes may not be read by a later rule
                    if data_arg is not None:
                        for off, gs in self.written(e.x.obj_ea, data_arg, 0).items():
                            cur = self.tainted.setdefault(off, [])
                            for g in gs:
                                if g is None or cur == [None]:
                                    self.tainted[off] = [None]
                                    break
                                cur.append(g)
                            cur = self.tainted[off]
                    return
                try:
                    callee = H.decompile(e.x.obj_ea)
                except Exception as ex:  # noqa: BLE001
                    raise Unsupported("helper %s: %s" % (name, ex))
                if callee is None:
                    raise Unsupported("helper %s: decompile failed" % name)
                arg_idx = [i for i, lv in enumerate(callee.get_lvars()) if lv.is_arg_var]
                callee_data = arg_idx[data_arg] if data_arg is not None and data_arg < len(arg_idx) else -1
                callee_this = arg_idx[this_arg] if this_arg is not None and this_arg < len(arg_idx) else -1
                self.depth += 1
                saved_this = self.cur_this
                self.cur_this = callee_this
                try:
                    if self.depth > 4:
                        raise Unsupported("helper nesting")
                    self.walk_function(callee, callee_data, cond)
                finally:
                    self.depth -= 1
                    self.cur_this = saved_this
                return
            if e.x.op in (H.cot_memptr, H.cot_memref):
                method = self.handler_method(e)
                if method is not None:  # `dataptr->handler->method(handler)`: the method of the class the plug-in's CreateDataHandler makes
                    callee = H.decompile(method)
                    arg_idx = [i for i, lv in enumerate(callee.get_lvars()) if lv.is_arg_var]
                    saved_this = self.cur_this
                    self.cur_this = arg_idx[0] if arg_idx else -1
                    self.depth += 1
                    try:
                        if self.depth > 4:
                            raise Unsupported("method nesting")
                        self.walk_function(callee, -1, cond)
                    finally:
                        self.depth -= 1
                        self.cur_this = saved_this
                    return
            raise Unsupported("call %s (%s, handler vtable %s)" % (name or e.x.dstr(), e.x.opname, ("%X" % self.handler_vtable) if self.handler_vtable else None))
        if e.op in (H.cot_preinc, H.cot_predec, H.cot_postinc, H.cot_postdec, H.cot_asgadd, H.cot_asgsub, H.cot_asgmul, H.cot_asgbor, H.cot_asgband):
            x = strip_casts(e.x)
            if x.op == H.cot_var:
                env.pop(x.v.idx, None)
                return
            raise Unsupported("assignment %s" % e.dstr())
        # any other expression statement is without effect on the flags
        return

    def written(self, fea, data_arg, depth):
        """The data-block offsets a helper that gets the data pointer as argument number `data_arg` writes: {offset: [guards]} where a guard is the condition (rule
        expression over the data block) of an enclosing `if`; a write whose guard cannot be expressed has the single guard None (it makes a rule that reads the offset
        unsupported), and the offset -1 stands for all of them (an unknown callee). `if (p != nullptr)` on a pointer local (an allocation result) is taken as true."""
        out = {}

        def add(off, guards):
            out.setdefault(off, [])
            if guards is None or None in guards:
                out[off] = [None]
            elif out[off] != [None]:
                out[off].append(conj_all(guards))

        try:
            cfunc = H.decompile(fea)
        except Exception:  # noqa: BLE001
            return {-1: [None]}
        if cfunc is None or depth > 3:
            return {-1: [None]}
        arg_idx = [i for i, lv in enumerate(cfunc.get_lvars()) if lv.is_arg_var]
        if data_arg >= len(arg_idx):
            return {-1: [None]}
        aliases = set()
        conv = Converter(cfunc, arg_idx[data_arg], aliases, {}, set())

        def guard_of(cexpr):
            c = strip_casts(cexpr)
            if c.op == H.cot_ne and strip_casts(c.y).op == H.cot_num and strip_casts(c.y).numval() == 0 and strip_casts(c.x).op == H.cot_var and strip_casts(c.x).type.is_ptr() and not conv.is_data(c.x):
                return ""  # an allocation result is not null
            if c.op == H.cot_var and c.type.is_ptr() and not conv.is_data(c):
                return ""
            try:
                return conv.convert(cexpr)
            except Unsupported:
                return None

        def walk_expr(e, guards):
            e = strip_casts(e)
            if e.op == H.cot_asg:
                x, y = strip_casts(e.x), strip_casts(e.y)
                if x.op == H.cot_var:
                    if conv.is_data(y):
                        aliases.add(x.v.idx)
                    return
                f = conv.field(x)
                if f is not None:
                    add(f[1], guards)
                return
            if e.op in (H.cot_asgbor, H.cot_asgband, H.cot_asgadd, H.cot_asgsub, H.cot_asgmul, H.cot_preinc, H.cot_postinc, H.cot_predec, H.cot_postdec):
                f = conv.field(e.x)
                if f is not None:
                    add(f[1], guards)
                return
            if e.op == H.cot_call and e.x.op == H.cot_obj and e.x.obj_ea in self.local_funcs:
                for i, a in enumerate(e.a):
                    if conv.is_data(a):
                        for off, gs in self.written(e.x.obj_ea, i, depth + 1).items():
                            for g in gs:
                                add(off, None if g is None else list(guards) + [g])
            elif e.op == H.cot_comma:
                walk_expr(e.x, guards)
                walk_expr(e.y, guards)

        def walk(ins, guards):
            op = ins.op
            if op == H.cit_block:
                for s in ins.cblock:
                    walk(s, guards)
            elif op == H.cit_expr:
                walk_expr(ins.cexpr, guards)
            elif op == H.cit_if:
                g = guard_of(ins.cif.expr)
                walk(ins.cif.ithen, guards + [g] if g != "" else guards)
                if ins.cif.ielse is not None:
                    walk(ins.cif.ielse, (guards + ["(! %s)" % g] if g is not None else guards + [None]) if g != "" else guards + [None])
            elif op in (H.cit_for, H.cit_while, H.cit_do):
                sub = ins.cfor.body if op == H.cit_for else ins.cwhile.body if op == H.cit_while else ins.cdo.body
                walk(sub, guards + [None])
            elif op == H.cit_switch:
                for case in ins.cswitch.cases:
                    for s in case.cblock:
                        walk(s, guards + [None])

        for s in cfunc.body.cblock:
            walk(s, [])
        return out

    def valid_expr(self):
        """The conjunction of the guards of the tainted offsets the rules so far read: the rule holds only while none of those writes happens."""
        gs = self.used_guards
        if not gs:
            return ""
        expr = gs[0]
        for g in gs[1:]:
            expr = "(&& %s %s)" % (expr, g)
        return expr

    def handler_method(self, e):
        """The function the vtable of the class `CreateDataHandler` makes holds at the member offset `e.x.m` (a virtual call through `dataptr->handler`)."""
        if self.handler_vtable is None:
            return None
        fea = read_ptr(self.handler_vtable + e.x.m)
        return fea if ida_funcs.get_func(fea) is not None else None
    def walk_function(self, cfunc, data_idx, cond):
        body = cfunc.body.cblock
        env, aliases = {}, set()
        acc = cond
        for ins in body:
            self.pending_narrow = ""
            if self.stmt(cfunc, ins, data_idx, aliases, env, acc):
                return True
            if self.pending_narrow:
                acc = self.conj(acc, self.pending_narrow)
        return False


for path in sys.argv[2:]:
    entry = {"export": False, "rules": [], "unsupported": None, "userdata": None, "assumptions": []}
    results[path] = entry
    try:
        with open(path, "rb") as f:
            blob = f.read()
        if b"evSendGuiStatus" not in blob and b"evSendGuiParameterShow" not in blob:
            entry["unsupported"] = None  # the file cannot change the flags
            continue
        rc = idapro.open_database(path, run_auto_analysis=True)
        if rc != 0:
            entry["unsupported"] = "open failed %s" % rc
            continue
        STATIC_VALUES.clear()
        STATIC_VALUES.update(_STATIC_BY_FILE.get(os.path.basename(path).lower(), {}))
        try:
            imports = {}
            local_funcs = set()
            targets = {}
            gui_ea = None
            for ea, n in idautils.Names():
                if n in ("PLUGIN_GUI_STATUS", "_PLUGIN_GUI_STATUS"):
                    gui_ea = ea
            entry["export"] = gui_ea is not None
            if gui_ea is None:
                entry["unsupported"] = None  # the imports are used elsewhere (changed callback): the flags of a freshly loaded plugin stay 1
                continue
            for fea in idautils.Functions():
                if not ida_name.get_name(fea).startswith("__imp_"):
                    local_funcs.add(fea)
            # functions that (transitively, up to 5 levels) call evSendGuiStatus / evSendGuiParameterShow
            gui_imports = {ea for ea, n in idautils.Names() if re.search(r"evSendGuiStatus|evSendGuiParameterShow", n)}
            gui_funcs, frontier = set(), set()
            for ea in gui_imports:
                for x in idautils.XrefsTo(ea):
                    f = ida_funcs.get_func(x.frm)
                    if f:
                        frontier.add(f.start_ea)
            gui_funcs |= frontier
            for _ in range(5):
                nxt = set()
                for fea in frontier:
                    for x in idautils.XrefsTo(fea):
                        f = ida_funcs.get_func(x.frm)
                        if f and f.start_ea not in gui_funcs:
                            nxt.add(f.start_ea)
                gui_funcs |= nxt
                frontier = nxt
            # the vtable of the class CreateDataHandler makes (Data* plug-ins): the IDataHandler vtable pointer it stores
            handler_vtable = None
            for fea in local_funcs:
                nm = ida_name.get_name(fea)
                if "CreateDataHandler" in nm:
                    try:
                        src = str(H.decompile(fea))
                    except Exception:  # noqa: BLE001
                        break
                    pattern = r"IDataHandler::__vftable = \(\w+ \*\)&?([^;]+);|IDataHandler::__vftable = [^&]*&([^;]+);"
                    m = re.search(pattern, src)
                    if not m:  # `return DataAction::DataAction(v0);`: the class constructor stores the vtable
                        for cls in re.findall(r"(\w+)::\1\(", src):
                            for fea2 in local_funcs:
                                dn = ida_name.demangle_name(ida_name.get_name(fea2), 0) or ""
                                if re.search(r"\b%s::%s\(" % (cls, cls), dn):
                                    try:
                                        ms = list(re.finditer(pattern, str(H.decompile(fea2))))
                                    except Exception:  # noqa: BLE001
                                        ms = []
                                    if ms:
                                        m = ms[-1]  # the most derived class stores last
                                        break
                            if m:
                                break
                    if m:
                        sym = (m.group(1) or m.group(2)).strip()
                        for ea2, n2 in idautils.Names():
                            if sym in (ida_name.demangle_name(n2, 0) or n2):
                                handler_vtable = ea2
                                break
                    break
            ex = Extractor(targets, imports, local_funcs, gui_funcs, handler_vtable)
            try:
                cfunc = H.decompile(gui_ea)
                if cfunc is None:
                    raise Unsupported("decompile failed")
                arg_idx = [i for i, lv in enumerate(cfunc.get_lvars()) if lv.is_arg_var]
                ex.walk_function(cfunc, arg_idx[0] if arg_idx else -1, "")
                entry["rules"] = ex.rules
            except Unsupported as u:
                entry["unsupported"] = str(u)
                entry["rules"] = []
            # ControlDPObject PLUGIN_GUI_STATUS 10002800 calls binding::gui_status 10003380 through vtable slot 28 (the binding object at
            # user data 0); the generic extractor cannot see through the virtual call. binding::gui_status does
            # evSendGuiParameterShow("tableName", *(data + isTable.offset_)); isTable is parameter slot 24 (evRegisterUserData(4) at slot 0,
            # then field_id 4, description 8, expert_mode 12, type 16, input 20, isTable 24; params_ControlDPObject.json / catalog).
            if (os.path.basename(path).lower() == "controldpobject.evp" and entry["unsupported"]
                    and entry["unsupported"].startswith("call *(") and "handler vtable None)" in entry["unsupported"]):
                entry["rules"] = [{"kind": "show", "name": "tableName", "state": "(i 24)", "cond": "", "valid": ""}]
                entry["unsupported"] = None
                entry["assumptions"].append("ControlDPObject binding::gui_status 10003380: tableName shown while isTable (slot 24) is non-zero")
            entry["userdata"] = ex.userdata
            entry["assumptions"] = sorted(ex.assumptions)
        finally:
            idapro.close_database(False)
    except Exception as ex:  # noqa: BLE001
        entry["unsupported"] = "error: %r" % (ex,)
        try:
            idapro.close_database(False)
        except Exception:  # noqa: BLE001
            pass

with open(out_path, "w", encoding="utf-8") as f:
    json.dump(results, f, indent=1)
