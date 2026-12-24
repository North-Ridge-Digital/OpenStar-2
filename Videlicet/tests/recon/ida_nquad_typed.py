"""Recover explicit vector operands for the Nquad border branch (workspace DB only)."""
import ida_auto
import ida_hexrays
import ida_loader
import ida_pro
import idc

ida_auto.auto_wait()
ida_hexrays.init_hexrays_plugin()
idc.parse_decls("struct NquadVec { float x; float y; float z; };", 0)
types = {
    0x10004F10: "float *__thiscall vec_copy_construct(float *self, const float *source);",
    0x10005210: "double __thiscall vec_normalize(float *self);",
    0x10005260: "float *__thiscall vec_assign(float *self, const float *source);",
    0x10005280: "float *__thiscall vec_add(const float *self, float *result, const float *rhs);",
    0x100052E0: "float *__thiscall vec_negate(const float *self, float *result);",
    0x10005310: "float *__thiscall vec_subtract(const float *self, float *result, const float *rhs);",
    0x10005350: "float *__thiscall vec_divide(const float *self, float *result, float scalar);",
    0x10005390: "float *__thiscall vec_multiply(const float *self, float *result, float scalar);",
    0x100053D0: "float *__thiscall vec_scale(float *self, float scalar);",
    0x10005400: "float *__stdcall vec_cross(float *result, const float *a, const float *b);",
    0x10005460: "double __stdcall vec_triple(const float *a, const float *b, const float *c);",
    0x100054B0: "float *__stdcall line_intersection(float *result, const float *p, const float *d, const float *q, const float *e);",
    0x10001320: "void __cdecl edge(NquadVec a, NquadVec b, NquadVec uv_a, NquadVec uv_b, int subdivisions, int endpoints);",
    0x10001580: "void __cdecl border_patch(NquadVec a, NquadVec b, NquadVec c, NquadVec d, NquadVec uv_a, NquadVec uv_b, NquadVec uv_c, NquadVec uv_d, int ii, int jj, int endpoints);",
}
for ea, declaration in types.items():
    if not idc.SetType(ea, declaration):
        raise RuntimeError(f"Failed to apply {ea:08x}: {declaration}")
with open(idc.ARGV[1], "w", encoding="utf-8") as out:
    for ea in (0x100023C0, 0x10001580, 0x100054B0):
        ida_hexrays.mark_cfunc_dirty(ea)
        out.write(f"// {ea:08x}\n{ida_hexrays.decompile(ea)}\n\n")
ida_loader.save_database(idc.get_idb_path(), 0)
ida_pro.qexit(0)
