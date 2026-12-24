// PdbLayout: re-organize an ILSpy project export into the original source layout recorded
// in the assembly's (portable) PDB.
//
//   PdbLayout <assembly> <portable.pdb> <ilspy-project-dir> <out-dir> [--prefix <original-root>]
//
// The PDB says, for every method with code, which original document and line it came from.
// From that:
//   * every top-level type goes to the document holding most of its (and its nested types')
//     method lines; types without code (enums, interfaces, delegates, attribute-only classes)
//     go to a document named after them when one exists, else to their ILSpy file name;
//   * types sharing a document are ordered by their first line;
//   * inside a type, methods/constructors/properties/events/nested types are ordered by their
//     first line; members without lines (fields, abstract/extern members) keep ILSpy's order and
//     stay before the first member that has one.
// Output paths are the original document paths relative to --prefix (or to the longest common
// directory of all documents). Anything that cannot be placed is reported, never dropped:
// layout.json lists every type with its document and the reason it went there.
using System.Reflection.Metadata;
using System.Reflection.Metadata.Ecma335;
using System.Reflection.PortableExecutable;
using System.Text;
using System.Text.Json;
using Microsoft.CodeAnalysis;
using Microsoft.CodeAnalysis.CSharp;
using Microsoft.CodeAnalysis.CSharp.Syntax;

static class Program
{
    static int Main(string[] args)
    {
        if (args.Length < 4) { Console.Error.WriteLine("usage: PdbLayout <assembly> <pdb> <ilspy-dir> <out-dir> [--prefix <dir>]"); return 2; }
        string asmPath = args[0], pdbPath = args[1], srcDir = args[2], outDir = args[3];
        string? prefix = null;
        for (int i = 4; i < args.Length - 1; i++) if (args[i] == "--prefix") prefix = args[i + 1];

        using var pe = new PEReader(File.OpenRead(asmPath));
        var md = pe.GetMetadataReader();
        using var pdbProvider = MetadataReaderProvider.FromPortablePdbStream(File.OpenRead(pdbPath));
        var pdb = pdbProvider.GetMetadataReader();

        // --- lines per method, documents per type -----------------------------------------
        var methodLine = new Dictionary<MethodDefinitionHandle, (string doc, int line)>();
        foreach (var h in pdb.MethodDebugInformation)
        {
            var info = pdb.GetMethodDebugInformation(h);
            if (info.SequencePointsBlob.IsNil) continue;
            foreach (var sp in info.GetSequencePoints())
            {
                if (sp.IsHidden) continue;
                var doc = pdb.GetString(pdb.GetDocument(sp.Document).Name);
                methodLine[h.ToDefinitionHandle()] = (doc, sp.StartLine);
                break;
            }
        }
        var allDocs = pdb.Documents.Select(d => pdb.GetString(pdb.GetDocument(d).Name))
            .Where(d => d.EndsWith(".cs", StringComparison.OrdinalIgnoreCase)).Distinct(StringComparer.OrdinalIgnoreCase).ToList();
        prefix ??= CommonDir(allDocs);

        string TypeName(TypeDefinitionHandle th)
        {
            var t = md.GetTypeDefinition(th);
            var n = md.GetString(t.Name);
            if (t.IsNested) return TypeName(t.GetDeclaringType()) + "+" + n;
            var ns = md.GetString(t.Namespace);
            return ns.Length > 0 ? ns + "." + n : n;
        }
        // all method lines of a type including nested types, keyed by top-level type
        var typeLines = new Dictionary<string, List<(string doc, int line)>>();
        var memberLines = new Dictionary<string, List<(string member, int line)>>(); // type -> (member name, line)
        foreach (var th in md.TypeDefinitions)
        {
            var t = md.GetTypeDefinition(th);
            var full = TypeName(th);
            var top = full.Split('+')[0];
            foreach (var mh in t.GetMethods())
            {
                if (!methodLine.TryGetValue(mh, out var dl)) continue;
                (typeLines.TryGetValue(top, out var l) ? l : typeLines[top] = new()).Add(dl);
                var mname = md.GetString(md.GetMethodDefinition(mh).Name);
                (memberLines.TryGetValue(full, out var ml) ? ml : memberLines[full] = new()).Add((mname, dl.line));
            }
        }

        // --- parse the ILSpy export --------------------------------------------------------
        var types = new List<TypeChunk>();
        var assemblyLevel = new List<string>();
        foreach (var file in Directory.EnumerateFiles(srcDir, "*.cs", SearchOption.AllDirectories))
        {
            var rel = Path.GetRelativePath(srcDir, file);
            if (rel.StartsWith("obj" + Path.DirectorySeparatorChar) || rel.StartsWith("bin" + Path.DirectorySeparatorChar)) continue;
            var tree = CSharpSyntaxTree.ParseText(File.ReadAllText(file), new CSharpParseOptions(LanguageVersion.Latest), file);
            var root = (CompilationUnitSyntax)tree.GetRoot();
            var usings = root.Usings.Select(u => u.ToString()).ToList();
            string ns = "";
            IEnumerable<MemberDeclarationSyntax> members = root.Members;
            if (root.Members.FirstOrDefault() is FileScopedNamespaceDeclarationSyntax fs) { ns = fs.Name.ToString(); members = fs.Members; usings.AddRange(fs.Usings.Select(u => u.ToString())); }
            else if (root.Members.FirstOrDefault() is NamespaceDeclarationSyntax nd) { ns = nd.Name.ToString(); members = nd.Members; usings.AddRange(nd.Usings.Select(u => u.ToString())); }
            var typeDecls = members.OfType<BaseTypeDeclarationSyntax>().Cast<MemberDeclarationSyntax>().Concat(members.OfType<DelegateDeclarationSyntax>()).ToList();
            if (typeDecls.Count == 0)
            {
                // e.g. Properties/AssemblyInfo.cs: keep verbatim
                assemblyLevel.Add(rel);
                continue;
            }
            foreach (var td in typeDecls)
            {
                var name = td switch { BaseTypeDeclarationSyntax b => b.Identifier.Text + Arity(b), DelegateDeclarationSyntax d => d.Identifier.Text + (d.TypeParameterList is { } tp ? "`" + tp.Parameters.Count : ""), _ => "?" };
                types.Add(new TypeChunk(ns, name, ns.Length > 0 ? ns + "." + name : name, usings, td, rel));
            }
        }

        // --- place types --------------------------------------------------------------------
        var docByName = allDocs.GroupBy(d => Path.GetFileNameWithoutExtension(d), StringComparer.OrdinalIgnoreCase)
            .ToDictionary(g => g.Key, g => g.ToList(), StringComparer.OrdinalIgnoreCase);
        var placement = new List<object>();
        foreach (var tc in types)
        {
            if (typeLines.TryGetValue(tc.FullName, out var lines) && lines.Count > 0)
            {
                var best = lines.GroupBy(l => l.doc, StringComparer.OrdinalIgnoreCase).OrderByDescending(g => g.Count()).First();
                tc.Doc = best.Key; tc.Line = best.Min(l => l.line); tc.Reason = "pdb";
            }
            else if (docByName.TryGetValue(tc.Name.Split('`')[0], out var cands))
            {
                var nsTail = tc.Namespace.Split('.').Last();
                tc.Doc = cands.FirstOrDefault(c => c.Contains(nsTail, StringComparison.OrdinalIgnoreCase)) ?? cands[0];
                tc.Line = int.MaxValue; tc.Reason = "name";
            }
            else
            {
                tc.Doc = null; tc.Line = int.MaxValue; tc.Reason = "unplaced";
            }
            placement.Add(new { type = tc.FullName, doc = tc.Doc, line = tc.Line == int.MaxValue ? (int?)null : tc.Line, reason = tc.Reason, ilspy = tc.IlspyFile });
        }

        // --- write --------------------------------------------------------------------------
        Directory.CreateDirectory(outDir);
        var groups = types.GroupBy(t => t.Doc is null ? "__ilspy__/" + t.IlspyFile : RelDoc(t.Doc!, prefix), StringComparer.OrdinalIgnoreCase);
        int files = 0;
        foreach (var g in groups)
        {
            var path = Path.Combine(outDir, g.Key.StartsWith("__ilspy__/") ? g.Key["__ilspy__/".Length..] : g.Key);
            Directory.CreateDirectory(Path.GetDirectoryName(path)!);
            var ordered = g.OrderBy(t => t.Line).ThenBy(t => t.FullName, StringComparer.Ordinal).ToList();
            var sb = new StringBuilder();
            foreach (var u in ordered.SelectMany(t => t.Usings).Distinct().OrderBy(u => u.StartsWith("using System") ? 0 : 1).ThenBy(u => u, StringComparer.Ordinal))
                sb.AppendLine(u);
            foreach (var nsGroup in ordered.GroupBy(t => t.Namespace))
            {
                sb.AppendLine();
                var indent = nsGroup.Key.Length > 0 ? "\t" : "";
                if (nsGroup.Key.Length > 0) sb.AppendLine($"namespace {nsGroup.Key}").AppendLine("{");
                bool first = true;
                foreach (var t in nsGroup)
                {
                    if (!first) sb.AppendLine();
                    first = false;
                    var node = Reorder(t.Decl, t.FullName, memberLines);
                    var text = node.ToFullString().Replace("\r\n", "\n").Trim('\n');
                    foreach (var line in text.Split('\n'))
                        sb.Append(line.Length > 0 ? indent + line : "").Append("\r\n");
                }
                if (nsGroup.Key.Length > 0) sb.AppendLine("}");
            }
            File.WriteAllText(path, sb.ToString(), new UTF8Encoding(true));
            files++;
        }
        foreach (var rel in assemblyLevel)
        {
            var dst = Path.Combine(outDir, rel);
            Directory.CreateDirectory(Path.GetDirectoryName(dst)!);
            File.Copy(Path.Combine(srcDir, rel), dst, true);
        }
        // non-C# resources the project needs (resx, embedded files) keep their ILSpy paths
        foreach (var file in Directory.EnumerateFiles(srcDir, "*", SearchOption.AllDirectories))
        {
            var rel = Path.GetRelativePath(srcDir, file);
            if (file.EndsWith(".cs") || file.EndsWith(".csproj") || rel.StartsWith("obj") || rel.StartsWith("bin")) continue;
            var dst = Path.Combine(outDir, rel);
            Directory.CreateDirectory(Path.GetDirectoryName(dst)!);
            File.Copy(file, dst, true);
        }
        File.WriteAllText(Path.Combine(outDir, "layout.json"), JsonSerializer.Serialize(new { prefix, documents = allDocs, placement }, new JsonSerializerOptions { WriteIndented = true }));
        var unplaced = types.Count(t => t.Reason == "unplaced");
        Console.WriteLine($"{Path.GetFileName(asmPath)}: {types.Count} types -> {files} files ({types.Count(t => t.Reason == "pdb")} by pdb lines, {types.Count(t => t.Reason == "name")} by name, {unplaced} kept at ILSpy path); {allDocs.Count} original documents");
        return 0;
    }

    static string Arity(BaseTypeDeclarationSyntax b) => b is TypeDeclarationSyntax t && t.TypeParameterList is { } tp ? "`" + tp.Parameters.Count : "";

    static string CommonDir(List<string> docs)
    {
        if (docs.Count == 0) return "";
        var parts = docs.Select(d => d.Replace('/', '\\').Split('\\')).ToList();
        int n = 0;
        while (parts.All(p => p.Length > n + 1) && parts.All(p => string.Equals(p[n], parts[0][n], StringComparison.OrdinalIgnoreCase))) n++;
        return string.Join("\\", parts[0].Take(n));
    }

    static string RelDoc(string doc, string prefix)
    {
        var d = doc.Replace('/', '\\');
        var p = prefix.Replace('/', '\\').TrimEnd('\\') + "\\";
        return d.StartsWith(p, StringComparison.OrdinalIgnoreCase) ? d[p.Length..] : Path.GetFileName(d);
    }

    // Order members by their first PDB line; members without a line keep relative order and
    // are emitted before the first lined member that follows them in ILSpy's order.
    static MemberDeclarationSyntax Reorder(MemberDeclarationSyntax decl, string fullName, Dictionary<string, List<(string member, int line)>> memberLines)
    {
        if (decl is not TypeDeclarationSyntax td) return decl;
        var key = fullName.Replace('`', '`');
        memberLines.TryGetValue(fullName, out var lines);
        var byName = (lines ?? new()).GroupBy(l => l.member).ToDictionary(g => g.Key, g => new Queue<int>(g.Select(x => x.line).OrderBy(x => x)));
        int? LineOf(MemberDeclarationSyntax m)
        {
            string? n = m switch
            {
                MethodDeclarationSyntax x => x.Identifier.Text,
                ConstructorDeclarationSyntax x => x.Modifiers.Any(SyntaxKind.StaticKeyword) ? ".cctor" : ".ctor",
                DestructorDeclarationSyntax => "Finalize",
                PropertyDeclarationSyntax x => "get_" + x.Identifier.Text,
                IndexerDeclarationSyntax => "get_Item",
                EventDeclarationSyntax x => "add_" + x.Identifier.Text,
                OperatorDeclarationSyntax x => "op_" + x.OperatorToken.Text,
                _ => null,
            };
            if (n is null) return null;
            if (byName.TryGetValue(n, out var q) && q.Count > 0) return q.Dequeue();
            if (m is PropertyDeclarationSyntax p && byName.TryGetValue("set_" + p.Identifier.Text, out var q2) && q2.Count > 0) return q2.Dequeue();
            return null;
        }
        var nestedLine = new Dictionary<MemberDeclarationSyntax, int?>();
        var items = td.Members.Select((m, i) => (m, i, line: m is BaseTypeDeclarationSyntax nt
            ? NestedFirstLine(fullName + "+" + nt.Identifier.Text + Arity(nt), memberLines)
            : LineOf(m))).ToList();
        // carry-forward key: unlined members sort just before the next lined member
        var keys = new double[items.Count];
        double next = double.MaxValue;
        for (int i = items.Count - 1; i >= 0; i--)
        {
            if (items[i].line is int l) { keys[i] = l; next = l; }
            else keys[i] = next - 0.5;
        }
        // fields and other unlined members that lead the type stay at the top
        var ordered = items.Select((it, i) => (it.m, key: keys[i], it.i)).OrderBy(x => x.key).ThenBy(x => x.i).Select(x => x.m).ToList();
        var newMembers = ordered.Select(m => m is TypeDeclarationSyntax nt ? (MemberDeclarationSyntax)Reorder(nt, fullName + "+" + nt.Identifier.Text + Arity(nt), memberLines) : m);
        return td.WithMembers(SyntaxFactory.List(newMembers));
    }

    static int? NestedFirstLine(string fullName, Dictionary<string, List<(string member, int line)>> memberLines)
    {
        var ls = memberLines.Where(kv => kv.Key == fullName || kv.Key.StartsWith(fullName + "+")).SelectMany(kv => kv.Value).Select(v => v.line).ToList();
        return ls.Count > 0 ? ls.Min() : null;
    }
}

sealed class TypeChunk(string ns, string name, string fullName, List<string> usings, MemberDeclarationSyntax decl, string ilspyFile)
{
    public string Namespace { get; } = ns;
    public string Name { get; } = name;
    public string FullName { get; } = fullName;
    public List<string> Usings { get; } = usings;
    public MemberDeclarationSyntax Decl { get; } = decl;
    public string IlspyFile { get; } = ilspyFile;
    public string? Doc { get; set; }
    public int Line { get; set; }
    public string Reason { get; set; } = "";
}
