// WinPdbLines: dumps the line ranges of every method from a classic Windows PDB (as written by
// the F# 2.0 / VS2010 compilers) using the DiaSymReader native reader.
//
//   WinPdbLines <assembly> <pdb> [--points]
//
// One tab-separated line per method with sequence points, in metadata (MethodDef) order:
//   token  declaringType  method  document  firstLine  lastLine  points
// With --points every sequence point follows as an indented line: startLine:startCol-endLine:endCol (IL offset).
using System.Reflection.Metadata;
using System.Reflection.Metadata.Ecma335;
using System.Reflection.PortableExecutable;
using System.Runtime.InteropServices;
using Microsoft.DiaSymReader;

static class Program
{
    static int Main(string[] args)
    {
        if (args.Length < 2) { Console.Error.WriteLine("usage: WinPdbLines <assembly> <pdb>"); return 2; }
        using var pe = new PEReader(File.OpenRead(args[0]));
        var md = pe.GetMetadataReader();
        using var pdbStream = File.OpenRead(args[1]);
        var reader = SymUnmanagedReaderFactory.CreateReader<ISymUnmanagedReader3>(pdbStream, new MdProvider(md), SymUnmanagedReaderCreationOptions.UseAlternativeLoadPath | SymUnmanagedReaderCreationOptions.UseComRegistry);
        foreach (var mh in md.MethodDefinitions)
        {
            var m = md.GetMethodDefinition(mh);
            int token = MetadataTokens.GetToken(mh);
            if (reader.GetMethod(token, out var sm) != 0 || sm == null) continue;
            var pts = sm.GetSequencePoints().Where(p => !p.IsHidden).ToList();
            if (pts.Count == 0) continue;
            var t = md.GetTypeDefinition(m.GetDeclaringType());
            string tn = TypeName(md, m.GetDeclaringType());
            var doc = pts[0].Document.GetName();
            Console.WriteLine($"{token:X8}\t{tn}\t{md.GetString(m.Name)}\t{doc}\t{pts.Min(p => p.StartLine)}\t{pts.Max(p => p.EndLine)}\t{pts.Count}");
            if (args.Contains("--points"))
                foreach (var p in pts.OrderBy(p => p.StartLine).ThenBy(p => p.StartColumn))
                    Console.WriteLine($"\t{p.StartLine}:{p.StartColumn}-{p.EndLine}:{p.EndColumn}\t(IL_{p.Offset:X4})");
        }
        return 0;
    }
    static string TypeName(MetadataReader md, TypeDefinitionHandle h)
    {
        var t = md.GetTypeDefinition(h);
        var n = md.GetString(t.Name);
        if (t.GetDeclaringType() is { IsNil: false } d) return TypeName(md, d) + "/" + n;
        var ns = md.GetString(t.Namespace);
        return ns.Length > 0 ? ns + "." + n : n;
    }
}

sealed class MdProvider : ISymReaderMetadataProvider
{
    readonly MetadataReader md;
    public MdProvider(MetadataReader md) { this.md = md; }
    public unsafe bool TryGetStandaloneSignature(int standaloneSignatureToken, out byte* signature, out int length)
    {
        var sig = md.GetStandaloneSignature((StandaloneSignatureHandle)MetadataTokens.Handle(standaloneSignatureToken));
        var br = md.GetBlobReader(sig.Signature);
        signature = br.StartPointer; length = br.Length; return true;
    }
    public bool TryGetTypeDefinitionInfo(int typeDefinitionToken, out string namespaceName, out string typeName, out System.Reflection.TypeAttributes attributes)
    {
        var t = md.GetTypeDefinition((TypeDefinitionHandle)MetadataTokens.Handle(typeDefinitionToken));
        namespaceName = md.GetString(t.Namespace); typeName = md.GetString(t.Name); attributes = t.Attributes; return true;
    }
    public bool TryGetTypeReferenceInfo(int typeReferenceToken, out string namespaceName, out string typeName)
    {
        var t = md.GetTypeReference((TypeReferenceHandle)MetadataTokens.Handle(typeReferenceToken));
        namespaceName = md.GetString(t.Namespace); typeName = md.GetString(t.Name); return true;
    }
}
