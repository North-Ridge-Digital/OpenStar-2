// ILDump: canonical text dump of a .NET assembly for build-vs-original comparison.
//
//   ILDump il    <assembly>   metadata + IL of every method, sorted by name, tokens
//                             resolved to names (order of definition is ignored)
//   ILDump order <assembly>   definition order only: top-level types in TypeDef order
//                             and the members of each type in metadata order
//
// The `il` output of two builds of the same source with the same compiler and
// switches is identical regardless of the order in which source files were passed
// to csc; the `order` output shows exactly that order.
using System.Collections.Immutable;
using System.Reflection;
using System.Reflection.Emit;
using System.Reflection.Metadata;
using System.Reflection.Metadata.Ecma335;
using System.Reflection.PortableExecutable;
using System.Security.Cryptography;
using System.Text;

static class Program
{
    static MetadataReader md;
    static PEReader pe;
    static readonly Dictionary<short, OpCode> ops = new();

    static int Main(string[] args)
    {
        if (args.Length != 2) { Console.Error.WriteLine("usage: ILDump il|order <assembly>"); return 2; }
        foreach (var f in typeof(OpCodes).GetFields(BindingFlags.Public | BindingFlags.Static))
        {
            var op = (OpCode)f.GetValue(null);
            ops[op.Value] = op;
        }
        using var fs = File.OpenRead(args[1]);
        pe = new PEReader(fs);
        md = pe.GetMetadataReader();
        var o = new StringBuilder();
        if (args[0] == "order") DumpOrder(o); else DumpAll(o);
        var stdout = new StreamWriter(Console.OpenStandardOutput(), new UTF8Encoding(false)) { NewLine = "\n" };
        stdout.Write(o.ToString());
        stdout.Flush();
        return 0;
    }

    // ---------------------------------------------------------------- order
    static void DumpOrder(StringBuilder o)
    {
        foreach (var h in md.GetAssemblyDefinition().GetCustomAttributes())
        {
            var a = md.GetCustomAttribute(h);
            o.Append("assembly-attr ").Append(Tok(a.Constructor)).Append(' ').Append(Hex(md.GetBlobBytes(a.Value))).Append('\n');
        }
        foreach (var h in md.GetModuleDefinition().GetCustomAttributes())
        {
            var a = md.GetCustomAttribute(h);
            o.Append("module-attr ").Append(Tok(a.Constructor)).Append(' ').Append(Hex(md.GetBlobBytes(a.Value))).Append('\n');
        }
        foreach (var th in md.TypeDefinitions)
        {
            var t = md.GetTypeDefinition(th);
            o.Append("type ").Append(TypeDefName(th)).Append('\n');
            foreach (var f in t.GetFields()) o.Append("  field ").Append(md.GetString(md.GetFieldDefinition(f).Name)).Append('\n');
            foreach (var m in t.GetMethods()) o.Append("  method ").Append(MethodDefName(m, false)).Append('\n');
        }
    }

    // ---------------------------------------------------------------- full dump
    static void DumpAll(StringBuilder o)
    {
        var asm = md.GetAssemblyDefinition();
        o.Append("assembly ").Append(md.GetString(asm.Name)).Append(' ').Append(asm.Version)
         .Append(" flags=").Append(asm.Flags).Append(" hash=").Append(asm.HashAlgorithm)
         .Append(" publickey=").Append(asm.PublicKey.IsNil ? "none" : Hash(md.GetBlobBytes(asm.PublicKey))).Append('\n');
        Attrs(o, "  ", asm.GetCustomAttributes());
        o.Append("module\n");
        Attrs(o, "  ", md.GetModuleDefinition().GetCustomAttributes());
        foreach (var r in md.AssemblyReferences.Select(h => md.GetAssemblyReference(h))
                     .Select(r => $"assemblyref {md.GetString(r.Name)} {r.Version} token={(r.PublicKeyOrToken.IsNil ? "null" : Hex(md.GetBlobBytes(r.PublicKeyOrToken)))}").OrderBy(s => s, StringComparer.Ordinal))
            o.Append(r).Append('\n');
        foreach (var rh in md.ManifestResources)
        {
            var r = md.GetManifestResource(rh);
            o.Append("resource ").Append(md.GetString(r.Name)).Append(' ').Append(r.Attributes);
            if (r.Implementation.IsNil)
            {
                var dir = pe.PEHeaders.CorHeader.ResourcesDirectory;
                var data = pe.GetSectionData(dir.RelativeVirtualAddress).GetContent((int)r.Offset, 4);
                int len = BitConverter.ToInt32(data.ToArray(), 0);
                var bytes = pe.GetSectionData(dir.RelativeVirtualAddress).GetContent((int)r.Offset + 4, len);
                o.Append(" size=").Append(len).Append(" sha=").Append(Hash(bytes.ToArray()));
            }
            o.Append('\n');
        }
        var types = md.TypeDefinitions.Select(h => (h, name: TypeDefName(h))).OrderBy(x => x.name, StringComparer.Ordinal);
        foreach (var (th, name) in types) DumpType(o, th, name);
    }

    static void DumpType(StringBuilder o, TypeDefinitionHandle th, string name)
    {
        var t = md.GetTypeDefinition(th);
        o.Append("\ntype ").Append(name).Append(" [").Append(t.Attributes).Append(']');
        if (!t.BaseType.IsNil) o.Append(" : ").Append(Tok(t.BaseType));
        o.Append('\n');
        foreach (var i in t.GetInterfaceImplementations().Select(i => Tok(md.GetInterfaceImplementation(i).Interface)).OrderBy(s => s, StringComparer.Ordinal))
            o.Append("  implements ").Append(i).Append('\n');
        foreach (var gp in t.GetGenericParameters()) GenericParam(o, "  ", gp);
        var layout = t.GetLayout();
        if (!layout.IsDefault) o.Append("  layout pack=").Append(layout.PackingSize).Append(" size=").Append(layout.Size).Append('\n');
        Attrs(o, "  ", t.GetCustomAttributes());

        foreach (var (fh, fname) in t.GetFields().Select(f => (f, md.GetString(md.GetFieldDefinition(f).Name))).OrderBy(x => x.Item2, StringComparer.Ordinal))
        {
            var f = md.GetFieldDefinition(fh);
            o.Append("  field ").Append(fname).Append(" [").Append(f.Attributes).Append("] ").Append(f.DecodeSignature(Sig.I, null));
            var c = f.GetDefaultValue();
            if (!c.IsNil) o.Append(" = ").Append(md.GetConstant(c).TypeCode).Append(':').Append(Hex(md.GetBlobBytes(md.GetConstant(c).Value)));
            if ((f.Attributes & FieldAttributes.HasFieldRVA) != 0)
            {
                int rva = f.GetRelativeVirtualAddress();
                o.Append(" rva-data");
            }
            if (f.GetOffset() >= 0) o.Append(" offset=").Append(f.GetOffset());
            o.Append('\n');
            Attrs(o, "    ", f.GetCustomAttributes());
        }
        foreach (var p in t.GetProperties().Select(h => md.GetPropertyDefinition(h)).Select(p =>
                 {
                     var a = p.GetAccessors();
                     var sb = new StringBuilder();
                     sb.Append("  property ").Append(md.GetString(p.Name)).Append(" [").Append(p.Attributes).Append("] ").Append(SigStr(p.DecodeSignature(Sig.I, null)));
                     if (!a.Getter.IsNil) sb.Append(" get=").Append(md.GetString(md.GetMethodDefinition(a.Getter).Name));
                     if (!a.Setter.IsNil) sb.Append(" set=").Append(md.GetString(md.GetMethodDefinition(a.Setter).Name));
                     sb.Append('\n');
                     Attrs(sb, "    ", p.GetCustomAttributes());
                     return sb.ToString();
                 }).OrderBy(s => s, StringComparer.Ordinal))
            o.Append(p);
        foreach (var e in t.GetEvents().Select(h => md.GetEventDefinition(h)).Select(e =>
                 {
                     var a = e.GetAccessors();
                     var sb = new StringBuilder();
                     sb.Append("  event ").Append(md.GetString(e.Name)).Append(' ').Append(Tok(e.Type));
                     if (!a.Adder.IsNil) sb.Append(" add=").Append(md.GetString(md.GetMethodDefinition(a.Adder).Name));
                     if (!a.Remover.IsNil) sb.Append(" remove=").Append(md.GetString(md.GetMethodDefinition(a.Remover).Name));
                     sb.Append('\n');
                     Attrs(sb, "    ", e.GetCustomAttributes());
                     return sb.ToString();
                 }).OrderBy(s => s, StringComparer.Ordinal))
            o.Append(e);
        var impls = t.GetMethodImplementations().Select(h => md.GetMethodImplementation(h))
            .Select(mi => $"  override {Tok(mi.MethodDeclaration)} with {Tok(mi.MethodBody)}\n").OrderBy(s => s, StringComparer.Ordinal);
        foreach (var s in impls) o.Append(s);

        var methods = t.GetMethods().Select(mh => (mh, key: MethodDefName(mh, false))).OrderBy(x => x.key, StringComparer.Ordinal);
        foreach (var (mh, key) in methods) DumpMethod(o, mh, key);
    }

    static void DumpMethod(StringBuilder o, MethodDefinitionHandle mh, string key)
    {
        var m = md.GetMethodDefinition(mh);
        o.Append("  method ").Append(key).Append(" [").Append(m.Attributes).Append("] impl=").Append(m.ImplAttributes).Append('\n');
        foreach (var gp in m.GetGenericParameters()) GenericParam(o, "    ", gp);
        Attrs(o, "    ", m.GetCustomAttributes());
        foreach (var ph in m.GetParameters())
        {
            var p = md.GetParameter(ph);
            o.Append("    param ").Append(p.SequenceNumber).Append(' ').Append(md.GetString(p.Name)).Append(" [").Append(p.Attributes).Append(']');
            var c = p.GetDefaultValue();
            if (!c.IsNil) o.Append(" = ").Append(md.GetConstant(c).TypeCode).Append(':').Append(Hex(md.GetBlobBytes(md.GetConstant(c).Value)));
            o.Append('\n');
            Attrs(o, "      ", p.GetCustomAttributes());
        }
        if (m.RelativeVirtualAddress == 0) return;
        var body = pe.GetMethodBody(m.RelativeVirtualAddress);
        o.Append("    maxstack ").Append(body.MaxStack).Append(" initlocals ").Append(body.LocalVariablesInitialized).Append('\n');
        if (!body.LocalSignature.IsNil)
        {
            var locals = md.GetStandaloneSignature(body.LocalSignature).DecodeLocalSignature(Sig.I, null);
            o.Append("    locals (").Append(string.Join(", ", locals)).Append(")\n");
        }
        foreach (var r in body.ExceptionRegions)
            o.Append("    .try ").Append(r.TryOffset.ToString("X4")).Append('+').Append(r.TryLength).Append(' ').Append(r.Kind)
             .Append(" handler ").Append(r.HandlerOffset.ToString("X4")).Append('+').Append(r.HandlerLength)
             .Append(r.Kind == ExceptionRegionKind.Catch ? " " + Tok(r.CatchType) : r.Kind == ExceptionRegionKind.Filter ? " filter " + r.FilterOffset.ToString("X4") : "").Append('\n');
        var il = body.GetILReader();
        while (il.RemainingBytes > 0)
        {
            int off = il.Offset;
            short v = il.ReadByte();
            if (v == 0xFE) v = (short)(0xFE00 | il.ReadByte());
            var op = ops[v];
            o.Append("    IL_").Append(off.ToString("X4")).Append(": ").Append(op.Name);
            switch (op.OperandType)
            {
                case OperandType.InlineNone: break;
                case OperandType.ShortInlineBrTarget: { int d = il.ReadSByte(); o.Append(" IL_").Append((il.Offset + d).ToString("X4")); break; }
                case OperandType.InlineBrTarget: { int d = il.ReadInt32(); o.Append(" IL_").Append((il.Offset + d).ToString("X4")); break; }
                case OperandType.ShortInlineI: o.Append(' ').Append(op == OpCodes.Ldc_I4_S ? il.ReadSByte() : il.ReadByte()); break;
                case OperandType.ShortInlineVar: o.Append(' ').Append(il.ReadByte()); break;
                case OperandType.InlineVar: o.Append(' ').Append(il.ReadUInt16()); break;
                case OperandType.InlineI: o.Append(' ').Append(il.ReadInt32()); break;
                case OperandType.InlineI8: o.Append(' ').Append(il.ReadInt64()); break;
                case OperandType.ShortInlineR: o.Append(' ').Append(BitConverter.SingleToInt32Bits(il.ReadSingle()).ToString("X8")); break;
                case OperandType.InlineR: o.Append(' ').Append(BitConverter.DoubleToInt64Bits(il.ReadDouble()).ToString("X16")); break;
                case OperandType.InlineSwitch:
                    {
                        int n = il.ReadInt32();
                        var d = new int[n];
                        for (int i = 0; i < n; i++) d[i] = il.ReadInt32();
                        int b = il.Offset;
                        o.Append(" (").Append(string.Join(", ", d.Select(x => "IL_" + (b + x).ToString("X4")))).Append(')');
                        break;
                    }
                case OperandType.InlineString:
                    o.Append(' ').Append(Quote(md.GetUserString(MetadataTokens.UserStringHandle(il.ReadInt32() & 0xFFFFFF)))); break;
                default:
                    o.Append(' ').Append(Tok(MetadataTokens.EntityHandle(il.ReadInt32()))); break;
            }
            o.Append('\n');
        }
    }

    // ---------------------------------------------------------------- helpers
    static void GenericParam(StringBuilder o, string ind, GenericParameterHandle h)
    {
        var gp = md.GetGenericParameter(h);
        o.Append(ind).Append("generic ").Append(gp.Index).Append(' ').Append(md.GetString(gp.Name)).Append(" [").Append(gp.Attributes).Append(']');
        foreach (var c in gp.GetConstraints()) o.Append(" : ").Append(Tok(md.GetGenericParameterConstraint(c).Type));
        o.Append('\n');
    }

    static void Attrs(StringBuilder o, string ind, CustomAttributeHandleCollection c)
    {
        foreach (var s in c.Select(h => md.GetCustomAttribute(h)).Select(a => $"{ind}attr {Tok(a.Constructor)} {Hex(md.GetBlobBytes(a.Value))}").OrderBy(s => s, StringComparer.Ordinal))
            o.Append(s).Append('\n');
    }

    static string TypeDefName(TypeDefinitionHandle h)
    {
        var t = md.GetTypeDefinition(h);
        var n = md.GetString(t.Name);
        var decl = t.GetDeclaringType();
        if (!decl.IsNil) return TypeDefName(decl) + "/" + n;
        var ns = md.GetString(t.Namespace);
        return ns.Length == 0 ? n : ns + "." + n;
    }

    static string TypeRefName(TypeReferenceHandle h)
    {
        var t = md.GetTypeReference(h);
        var n = md.GetString(t.Name);
        if (t.ResolutionScope.Kind == HandleKind.TypeReference) return TypeRefName((TypeReferenceHandle)t.ResolutionScope) + "/" + n;
        var ns = md.GetString(t.Namespace);
        string scope = t.ResolutionScope.Kind == HandleKind.AssemblyReference
            ? "[" + md.GetString(md.GetAssemblyReference((AssemblyReferenceHandle)t.ResolutionScope).Name) + "]" : "";
        return scope + (ns.Length == 0 ? n : ns + "." + n);
    }

    static string MethodDefName(MethodDefinitionHandle h, bool qualified)
    {
        var m = md.GetMethodDefinition(h);
        var sig = m.DecodeSignature(Sig.I, null);
        var gp = m.GetGenericParameters().Count;
        var s = md.GetString(m.Name) + (gp > 0 ? "``" + gp : "") + SigStr(sig);
        return qualified ? TypeDefName(m.GetDeclaringType()) + "::" + s : s;
    }

    static string SigStr(MethodSignature<string> s) =>
        "(" + string.Join(", ", s.ParameterTypes) + ") : " + s.ReturnType + (s.Header.IsInstance ? "" : " static") +
        (s.Header.CallingConvention == SignatureCallingConvention.VarArgs ? " vararg" : "");

    internal static string Tok(EntityHandle h)
    {
        switch (h.Kind)
        {
            case HandleKind.TypeDefinition: return TypeDefName((TypeDefinitionHandle)h);
            case HandleKind.TypeReference: return TypeRefName((TypeReferenceHandle)h);
            case HandleKind.TypeSpecification: return md.GetTypeSpecification((TypeSpecificationHandle)h).DecodeSignature(Sig.I, null);
            case HandleKind.MethodDefinition: return MethodDefName((MethodDefinitionHandle)h, true);
            case HandleKind.FieldDefinition:
                {
                    var f = md.GetFieldDefinition((FieldDefinitionHandle)h);
                    return TypeDefName(f.GetDeclaringType()) + "::" + md.GetString(f.Name);
                }
            case HandleKind.MemberReference:
                {
                    var r = md.GetMemberReference((MemberReferenceHandle)h);
                    var parent = Tok(r.Parent);
                    if (r.GetKind() == MemberReferenceKind.Method)
                        return parent + "::" + md.GetString(r.Name) + SigStr(r.DecodeMethodSignature(Sig.I, null));
                    return parent + "::" + md.GetString(r.Name) + " : " + r.DecodeFieldSignature(Sig.I, null);
                }
            case HandleKind.MethodSpecification:
                {
                    var s = md.GetMethodSpecification((MethodSpecificationHandle)h);
                    return Tok(s.Method) + "<" + string.Join(", ", s.DecodeSignature(Sig.I, null)) + ">";
                }
            case HandleKind.StandaloneSignature:
                {
                    var s = md.GetStandaloneSignature((StandaloneSignatureHandle)h);
                    return s.GetKind() == StandaloneSignatureKind.Method ? SigStr(s.DecodeMethodSignature(Sig.I, null)) : "localsig";
                }
            case HandleKind.ModuleReference: return "module " + md.GetString(md.GetModuleReference((ModuleReferenceHandle)h).Name);
            default: return h.Kind.ToString();
        }
    }

    static string Quote(string s)
    {
        var b = new StringBuilder("\"");
        foreach (var c in s)
            if (c == '"' || c == '\\') b.Append('\\').Append(c);
            else if (c < 32 || c > 126) b.Append("\\u").Append(((int)c).ToString("X4"));
            else b.Append(c);
        return b.Append('"').ToString();
    }

    static string Hex(byte[] b) => Convert.ToHexString(b);
    static string Hash(byte[] b) => Convert.ToHexString(SHA256.HashData(b))[..16];

    sealed class Sig : ISignatureTypeProvider<string, object>
    {
        public static readonly Sig I = new();
        public string GetArrayType(string e, ArrayShape s) => e + "[" + new string(',', s.Rank - 1) + "]";
        public string GetByReferenceType(string e) => e + "&";
        public string GetFunctionPointerType(MethodSignature<string> s) => "method " + SigStr(s);
        public string GetGenericInstantiation(string g, ImmutableArray<string> a) => g + "<" + string.Join(", ", a) + ">";
        public string GetGenericMethodParameter(object c, int i) => "!!" + i;
        public string GetGenericTypeParameter(object c, int i) => "!" + i;
        public string GetModifiedType(string m, string u, bool req) => u + (req ? " modreq(" : " modopt(") + m + ")";
        public string GetPinnedType(string e) => e + " pinned";
        public string GetPointerType(string e) => e + "*";
        public string GetPrimitiveType(PrimitiveTypeCode c) => c.ToString();
        public string GetSZArrayType(string e) => e + "[]";
        public string GetTypeFromDefinition(MetadataReader r, TypeDefinitionHandle h, byte k) => TypeDefName(h);
        public string GetTypeFromReference(MetadataReader r, TypeReferenceHandle h, byte k) => TypeRefName(h);
        public string GetTypeFromSpecification(MetadataReader r, object c, TypeSpecificationHandle h, byte k) => Tok(h);
    }
}
