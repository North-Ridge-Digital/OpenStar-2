// IlRefs: what the code of an assembly *uses*, independent of how the compiler laid it out:
//   * every string literal (ldstr, the #US heap), with its count of ldstr sites;
//   * every external member reference (MemberRef: parent type :: name), with its count of call sites,
//   * every external type reference.
// Comparing two dumps (orig vs rebuilt) catches wrong literals (messages, XPath, file names) and
// missing or extra calls into other assemblies, which a shape diff (ApiDiff) cannot see.
//
//   IlRefs <assembly> > out.txt      (sorted lines: "str <count> <literal>", "ref <count> <member>", "type <name>")
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Reflection.Metadata;
using System.Reflection.Metadata.Ecma335;
using System.Reflection.PortableExecutable;

static class Program
{
    static int Main(string[] args)
    {
        using var pe = new PEReader(File.OpenRead(args[0]));
        var md = pe.GetMetadataReader();
        var strs = new Dictionary<string, int>();
        var refs = new Dictionary<string, int>();
        foreach (var h in md.MethodDefinitions)
        {
            var m = md.GetMethodDefinition(h);
            if (m.RelativeVirtualAddress == 0) continue;
            var il = pe.GetMethodBody(m.RelativeVirtualAddress).GetILReader();
            while (il.RemainingBytes > 0)
            {
                int op = il.ReadByte();
                if (op == 0xFE) op = 0xFE00 | il.ReadByte();
                int size = OperandSize(op, ref il);
                if (size == 4 && (op == 0x72 || IsTokenOp(op)))
                {
                    int tok = il.ReadInt32();
                    if (op == 0x72) { var s = md.GetUserString(MetadataTokens.UserStringHandle(tok & 0xFFFFFF)); Inc(strs, Escape(s)); continue; }
                    var handle = MetadataTokens.EntityHandle(tok);
                    if (handle.Kind == HandleKind.MemberReference) Inc(refs, MemberRefName(md, (MemberReferenceHandle)handle));
                    else if (handle.Kind == HandleKind.MethodSpecification)
                    {
                        var ms = md.GetMethodSpecification((MethodSpecificationHandle)handle);
                        if (ms.Method.Kind == HandleKind.MemberReference) Inc(refs, MemberRefName(md, (MemberReferenceHandle)ms.Method));
                    }
                }
                else il.Offset += size;
            }
        }
        var lines = new List<string>();
        lines.AddRange(strs.Select(kv => $"str {kv.Value} {kv.Key}"));
        lines.AddRange(refs.Select(kv => $"ref {kv.Value} {kv.Key}"));
        foreach (var th in md.TypeReferences) lines.Add("type " + TypeRefName(md, th));
        foreach (var l in lines.Distinct().OrderBy(x => x, StringComparer.Ordinal)) Console.WriteLine(l);
        return 0;
    }
    static void Inc(Dictionary<string, int> d, string k) => d[k] = d.TryGetValue(k, out var n) ? n + 1 : 1;
    static string Escape(string s) => s.Replace("\\", "\\\\").Replace("\r", "\\r").Replace("\n", "\\n").Replace("\t", "\\t");
    static bool IsTokenOp(int op) => op is 0x28 or 0x29 or 0x6F or 0x73 or 0x7B or 0x7C or 0x7D or 0x7E or 0x7F or 0x80 or 0xD0 or 0xFE06 or 0xFE07;
    static string TypeRefName(MetadataReader md, TypeReferenceHandle h)
    {
        var t = md.GetTypeReference(h);
        var name = (t.Namespace.IsNil ? "" : md.GetString(t.Namespace) + ".") + md.GetString(t.Name);
        if (t.ResolutionScope.Kind == HandleKind.TypeReference) return TypeRefName(md, (TypeReferenceHandle)t.ResolutionScope) + "/" + name;
        return name;
    }
    static string MemberRefName(MetadataReader md, MemberReferenceHandle h)
    {
        var r = md.GetMemberReference(h);
        string parent = r.Parent.Kind switch
        {
            HandleKind.TypeReference => TypeRefName(md, (TypeReferenceHandle)r.Parent),
            HandleKind.TypeSpecification => "spec:" + SpecName(md, (TypeSpecificationHandle)r.Parent),
            _ => r.Parent.Kind.ToString()
        };
        return parent + "::" + md.GetString(r.Name);
    }
    static string SpecName(MetadataReader md, TypeSpecificationHandle h)
    {
        // generic instantiation: report the generic type definition's name only
        var blob = md.GetBlobReader(md.GetTypeSpecification(h).Signature);
        var code = blob.ReadSignatureTypeCode();
        if (code == SignatureTypeCode.GenericTypeInstance)
        {
            blob.ReadSignatureTypeCode();
            var th = blob.ReadTypeHandle();
            if (th.Kind == HandleKind.TypeReference) return TypeRefName(md, (TypeReferenceHandle)th);
            if (th.Kind == HandleKind.TypeDefinition) { var td = md.GetTypeDefinition((TypeDefinitionHandle)th); return md.GetString(td.Name); }
        }
        return code.ToString();
    }
    static int OperandSize(int op, ref BlobReader il)
    {
        switch (op)
        {
            case 0x20: case 0x22: case 0x28: case 0x29: case 0x38: case 0x39: case 0x3A: case 0x3B: case 0x3C: case 0x3D:
            case 0x3E: case 0x3F: case 0x40: case 0x41: case 0x42: case 0x43: case 0x44: case 0x6F: case 0x70: case 0x71:
            case 0x72: case 0x73: case 0x74: case 0x75: case 0x79: case 0x7B: case 0x7C: case 0x7D: case 0x7E: case 0x7F:
            case 0x80: case 0x81: case 0x8C: case 0x8D: case 0x8F: case 0xA3: case 0xA4: case 0xA5: case 0xC2: case 0xC6:
            case 0xD0: case 0xDD: case 0xFE06: case 0xFE07: case 0xFE15: case 0xFE16: case 0xFE1C:
                return 4;
            case 0x21: case 0x23: return 8;
            case 0x0E: case 0x0F: case 0x10: case 0x11: case 0x12: case 0x13: case 0x1F: case 0x2B: case 0x2C: case 0x2D:
            case 0x2E: case 0x2F: case 0x30: case 0x31: case 0x32: case 0x33: case 0x34: case 0x35: case 0x36: case 0x37:
            case 0xDE: case 0xFE12: case 0xFE19:
                return 1;
            case 0xFE09: case 0xFE0A: case 0xFE0B: case 0xFE0C: case 0xFE0D: case 0xFE0E: return 2;
            case 0x45: { int n = il.ReadInt32(); return n * 4; }
            default: return 0;
        }
    }
}
