// ApiDiff: compares the declared shape of two .NET assemblies (original vs. reconstruction).
// Every type, field, method, property and event is rendered as one canonical line including
// visibility, modifiers and the decoded signature; the two line sets are then diffed.
// Compiler-generated members (names containing '<') are skipped unless --all is given,
// because closure/iterator naming differs between compilers without changing behaviour.
//
//   ApiDiff <original.dll> <rebuilt.dll> [--all] [--public]
// exit code 0 = identical shape, 1 = differences, 2 = usage/IO error.
using System.Collections.Immutable;
using System.Reflection;
using System.Reflection.Metadata;
using System.Reflection.PortableExecutable;
using System.Text;

static class Program
{
    static int Main(string[] args)
    {
        var files = args.Where(a => !a.StartsWith("--")).ToArray();
        if (files.Length != 2) { Console.Error.WriteLine("usage: ApiDiff <original> <rebuilt> [--all] [--public]"); return 2; }
        var opt = new Options(args.Contains("--all"), args.Contains("--public"));
        var a = Shape.Read(files[0], opt);
        var b = Shape.Read(files[1], opt);
        var missing = a.Except(b).OrderBy(x => x, StringComparer.Ordinal).ToList();
        var extra = b.Except(a).OrderBy(x => x, StringComparer.Ordinal).ToList();
        foreach (var m in missing) Console.WriteLine("- " + m);
        foreach (var e in extra) Console.WriteLine("+ " + e);
        Console.WriteLine($"# {Path.GetFileName(files[0])}: {a.Count} members, missing {missing.Count}, extra {extra.Count}");
        return missing.Count + extra.Count == 0 ? 0 : 1;
    }
}

record Options(bool All, bool PublicOnly);

static class Shape
{
    public static HashSet<string> Read(string path, Options opt)
    {
        using var fs = File.OpenRead(path);
        using var pe = new PEReader(fs);
        var md = pe.GetMetadataReader();
        var p = new SigProvider(md);
        var set = new HashSet<string>(StringComparer.Ordinal);
        foreach (var th in md.TypeDefinitions)
        {
            var t = md.GetTypeDefinition(th);
            var tn = SigProvider.TypeDefName(md, th);
            if (tn == "<Module>" || (!opt.All && tn.Contains('<'))) continue;
            // Injected by newer C# compilers, not part of the reconstructed program.
            if (tn is "Microsoft.CodeAnalysis.EmbeddedAttribute" or "System.Runtime.CompilerServices.RefSafetyRulesAttribute"
                or "System.Runtime.CompilerServices.NullableAttribute" or "System.Runtime.CompilerServices.NullableContextAttribute"
                or "System.Runtime.CompilerServices.IsReadOnlyAttribute" or "System.Runtime.CompilerServices.IsUnmanagedAttribute"
                or "System.Runtime.CompilerServices.IsByRefLikeAttribute") continue;
            if (opt.PublicOnly && !IsPublicType(md, t)) continue;
            var baseT = t.BaseType.IsNil ? "" : " : " + p.Entity(t.BaseType);
            var ifaces = string.Join(",", t.GetInterfaceImplementations()
                .Select(i => p.Entity(md.GetInterfaceImplementation(i).Interface)).OrderBy(x => x, StringComparer.Ordinal));
            set.Add($"type {tn} [{TypeAttrs(t.Attributes)}]{baseT}{(ifaces.Length > 0 ? " impl " + ifaces : "")}");
            var gps = t.GetGenericParameters().Count;
            foreach (var fh in t.GetFields())
            {
                var f = md.GetFieldDefinition(fh);
                var n = md.GetString(f.Name);
                if (!opt.All && n.Contains('<')) continue;
                if (opt.PublicOnly && (f.Attributes & FieldAttributes.FieldAccessMask) is not (FieldAttributes.Public or FieldAttributes.Family or FieldAttributes.FamORAssem)) continue;
                var ft = f.DecodeSignature(p, null);
                var cv = f.GetDefaultValue().IsNil ? "" : " = " + Constant(md, f.GetDefaultValue());
                set.Add($"field {tn}::{n} [{f.Attributes & ~FieldAttributes.HasDefault}] {ft}{cv}");
            }
            foreach (var mh in t.GetMethods())
            {
                var m = md.GetMethodDefinition(mh);
                var n = md.GetString(m.Name);
                if (!opt.All && n.Contains('<')) continue;
                if (opt.PublicOnly && (m.Attributes & MethodAttributes.MemberAccessMask) is not (MethodAttributes.Public or MethodAttributes.Family or MethodAttributes.FamORAssem)) continue;
                var sig = m.DecodeSignature(p, null);
                var g = m.GetGenericParameters().Count;
                var ps = m.GetParameters().Select(h => md.GetParameter(h)).Where(x => x.SequenceNumber > 0)
                    .ToDictionary(x => x.SequenceNumber, x => (x.Attributes & (ParameterAttributes.Out | ParameterAttributes.In | ParameterAttributes.Optional)).ToString());
                var args = string.Join(", ", sig.ParameterTypes.Select((x, i) => ps.TryGetValue(i + 1, out var pa) && pa != "None" ? $"[{pa}] {x}" : x));
                var attrs = m.Attributes & ~(MethodAttributes.HideBySig | MethodAttributes.CheckAccessOnOverride);
                set.Add($"method {tn}::{n}{(g > 0 ? $"`{g}" : "")}({args}) : {sig.ReturnType} [{attrs}] [{m.ImplAttributes}]");
            }
            foreach (var ph in t.GetProperties())
            {
                var pr = md.GetPropertyDefinition(ph);
                var n = md.GetString(pr.Name);
                if (!opt.All && n.Contains('<')) continue;
                var sig = pr.DecodeSignature(p, null);
                var acc = pr.GetAccessors();
                var parts = string.Join(" ", new[] { acc.Getter.IsNil ? null : "get", acc.Setter.IsNil ? null : "set" }.Where(x => x != null));
                set.Add($"property {tn}::{n}({string.Join(", ", sig.ParameterTypes)}) : {sig.ReturnType} {{{parts}}}");
            }
            foreach (var eh in t.GetEvents())
            {
                var ev = md.GetEventDefinition(eh);
                var n = md.GetString(ev.Name);
                if (!opt.All && n.Contains('<')) continue;
                set.Add($"event {tn}::{n} : {p.Entity(ev.Type)}");
            }
        }
        return set;
    }

    static bool IsPublicType(MetadataReader md, TypeDefinition t)
    {
        var vis = t.Attributes & TypeAttributes.VisibilityMask;
        if (vis == TypeAttributes.Public) return true;
        if (vis is TypeAttributes.NestedPublic or TypeAttributes.NestedFamily or TypeAttributes.NestedFamORAssem)
            return IsPublicType(md, md.GetTypeDefinition(t.GetDeclaringType()));
        return false;
    }

    // Layout/charset bits are kept: they matter for interop structs.
    static string TypeAttrs(TypeAttributes a) => (a & ~TypeAttributes.BeforeFieldInit).ToString();

    static string Constant(MetadataReader md, ConstantHandle h)
    {
        var c = md.GetConstant(h);
        var r = md.GetBlobReader(c.Value);
        return c.TypeCode switch
        {
            ConstantTypeCode.Boolean => r.ReadBoolean().ToString(),
            ConstantTypeCode.Char => ((int)r.ReadChar()).ToString(),
            ConstantTypeCode.SByte => r.ReadSByte().ToString(),
            ConstantTypeCode.Byte => r.ReadByte().ToString(),
            ConstantTypeCode.Int16 => r.ReadInt16().ToString(),
            ConstantTypeCode.UInt16 => r.ReadUInt16().ToString(),
            ConstantTypeCode.Int32 => r.ReadInt32().ToString(),
            ConstantTypeCode.UInt32 => r.ReadUInt32().ToString(),
            ConstantTypeCode.Int64 => r.ReadInt64().ToString(),
            ConstantTypeCode.UInt64 => r.ReadUInt64().ToString(),
            ConstantTypeCode.Single => r.ReadSingle().ToString("R"),
            ConstantTypeCode.Double => r.ReadDouble().ToString("R"),
            ConstantTypeCode.String => "\"" + r.ReadUTF16(r.Length) + "\"",
            _ => "null",
        };
    }
}

sealed class SigProvider : ISignatureTypeProvider<string, object?>
{
    readonly MetadataReader md;
    public SigProvider(MetadataReader md) => this.md = md;

    public static string TypeDefName(MetadataReader md, TypeDefinitionHandle h)
    {
        var t = md.GetTypeDefinition(h);
        var n = md.GetString(t.Name);
        if (t.IsNested) return TypeDefName(md, t.GetDeclaringType()) + "/" + n;
        var ns = md.GetString(t.Namespace);
        return ns.Length > 0 ? ns + "." + n : n;
    }

    string TypeRefName(TypeReferenceHandle h)
    {
        var t = md.GetTypeReference(h);
        var n = md.GetString(t.Name);
        if (t.ResolutionScope.Kind == HandleKind.TypeReference) return TypeRefName((TypeReferenceHandle)t.ResolutionScope) + "/" + n;
        var ns = md.GetString(t.Namespace);
        return ns.Length > 0 ? ns + "." + n : n;
    }

    public string Entity(EntityHandle h) => h.Kind switch
    {
        HandleKind.TypeDefinition => TypeDefName(md, (TypeDefinitionHandle)h),
        HandleKind.TypeReference => TypeRefName((TypeReferenceHandle)h),
        HandleKind.TypeSpecification => md.GetTypeSpecification((TypeSpecificationHandle)h).DecodeSignature(this, null),
        _ => h.Kind.ToString(),
    };

    public string GetArrayType(string e, ArrayShape s) => e + "[" + new string(',', s.Rank - 1) + "]";
    public string GetByReferenceType(string e) => e + "&";
    public string GetFunctionPointerType(MethodSignature<string> s) => $"method {s.ReturnType}*({string.Join(",", s.ParameterTypes)})";
    public string GetGenericInstantiation(string g, ImmutableArray<string> a) => g + "<" + string.Join(",", a) + ">";
    public string GetGenericMethodParameter(object? c, int i) => "!!" + i;
    public string GetGenericTypeParameter(object? c, int i) => "!" + i;
    public string GetModifiedType(string m, string u, bool req) => u + (req ? " modreq(" : " modopt(") + m + ")";
    public string GetPinnedType(string e) => e + " pinned";
    public string GetPointerType(string e) => e + "*";
    public string GetPrimitiveType(PrimitiveTypeCode c) => c.ToString();
    public string GetSZArrayType(string e) => e + "[]";
    public string GetTypeFromDefinition(MetadataReader r, TypeDefinitionHandle h, byte k) => TypeDefName(r, h);
    public string GetTypeFromReference(MetadataReader r, TypeReferenceHandle h, byte k) => TypeRefName(h);
    public string GetTypeFromSpecification(MetadataReader r, object? c, TypeSpecificationHandle h, byte k) => Entity(h);
}
