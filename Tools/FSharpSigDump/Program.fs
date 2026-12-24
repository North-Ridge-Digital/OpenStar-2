// FSharpSigDump: prints the F# signature data (FSharpSignatureData resource) of an F#
// assembly as one canonical line per entity / union case / record field / value,
// so that an original F# assembly and a reconstruction can be diffed.
//
//   FSharpSigDump <assembly.dll> [--ref <dir-or-dll>]... [--fscore <FSharp.Core.dll with .sigdata/.optdata>]
//
// Every assembly in a --ref directory is passed as a reference (the target's own simple name is
// skipped there), together with the .NET Framework 4.0 reference assemblies from the
// Microsoft.NETFramework.ReferenceAssemblies.net40 package. Output is sorted and goes to stdout.
open System
open System.IO
open FSharp.Compiler.CodeAnalysis
open FSharp.Compiler.Symbols
open FSharp.Compiler.Text

let argv = Environment.GetCommandLineArgs() |> Array.skip 1
let rec parse (a: string list) (target, refs, fscore) =
    match a with
    | "--ref" :: r :: rest -> parse rest (target, r :: refs, fscore)
    | "--fscore" :: f :: rest -> parse rest (target, refs, Some f)
    | t :: rest -> parse rest (Some t, refs, fscore)
    | [] -> (target, List.rev refs, fscore)
let target, refArgs, fscoreArg = parse (List.ofArray argv) (None, [], None)
let target' = match target with Some t -> Path.GetFullPath t | None -> failwith "usage: FSharpSigDump <asm> [--ref dir]... [--fscore path]"
let targetName = Path.GetFileNameWithoutExtension target'

let nuget = Environment.GetEnvironmentVariable "NUGET_PACKAGES" |> Option.ofObj
            |> Option.defaultValue (Path.Combine(Environment.GetFolderPath Environment.SpecialFolder.UserProfile, ".nuget", "packages"))
let fxDir = Path.Combine(nuget, "microsoft.netframework.referenceassemblies.net40", "1.0.3", "build", ".NETFramework", "v4.0")
let fx = Directory.GetFiles(fxDir, "*.dll") |> List.ofArray
         |> List.filter (fun f -> try (System.Reflection.AssemblyName.GetAssemblyName f |> ignore); true with _ -> false)
let fscore = match fscoreArg with Some f -> Path.GetFullPath f | None -> failwith "--fscore required (FSharp.Core.dll next to its .sigdata/.optdata)"
let refs =
    [ for r in refArgs do
        if Directory.Exists r then
            for f in Directory.GetFiles(r) do
                if (f.EndsWith ".dll" || f.EndsWith ".exe") then yield Path.GetFullPath f
        else yield Path.GetFullPath r ]
    |> List.filter (fun f -> let n = Path.GetFileNameWithoutExtension f
                             not (String.Equals(n, targetName, StringComparison.OrdinalIgnoreCase))
                             && not (String.Equals(n, "FSharp.Core", StringComparison.OrdinalIgnoreCase)))
    |> List.filter (fun f -> try (System.Reflection.AssemblyName.GetAssemblyName f |> ignore); true with _ -> false)
let fxNames = fx |> List.map Path.GetFileNameWithoutExtension |> Set.ofList
let refs' = refs |> List.filter (fun f -> not (fxNames.Contains(Path.GetFileNameWithoutExtension f)))

let checker = FSharpChecker.Create()
let tmp = Path.Combine(Path.GetTempPath(), "fsigdump_" + string (Diagnostics.Process.GetCurrentProcess().Id))
Directory.CreateDirectory tmp |> ignore
let src = Path.Combine(tmp, "Dummy.fs")
File.WriteAllText(src, "module Dummy\nlet x = 1\n")
let opts =
    { ProjectFileName = Path.Combine(tmp, "Dummy.fsproj")
      ProjectId = None
      SourceFiles = [| src |]
      OtherOptions =
        [| yield "--noframework"; yield "--target:library"; yield "--simpleresolution"
           yield "-r:" + fscore
           for f in fx do yield "-r:" + f
           for f in refs' do yield "-r:" + f
           yield "-r:" + target' |]
      ReferencedProjects = [||]
      IsIncompleteTypeCheckEnvironment = false
      UseScriptResolutionRules = false
      LoadTime = DateTime.Now
      UnresolvedReferences = None
      OriginalLoadReferences = []
      Stamp = None }
let res = checker.ParseAndCheckProject(opts) |> Async.RunSynchronously
for d in res.Diagnostics do
    if d.Severity = FSharp.Compiler.Diagnostics.FSharpDiagnosticSeverity.Error then eprintfn "diag: %s" d.Message
let asm =
    res.ProjectContext.GetReferencedAssemblies()
    |> List.find (fun a -> a.FileName |> Option.exists (fun f -> String.Equals(Path.GetFullPath f, target', StringComparison.OrdinalIgnoreCase)))

let ctx = FSharpDisplayContext.Empty.WithShortTypeNames(false)
let fmt (t: FSharpType) = try t.Format(ctx) with e -> "<?" + e.Message + ">"
// FSharpAccessibility.IsInternal/IsPrivate cannot tell `internal` from `private` for an assembly read
// from disk, so print the raw access paths (TAccess of CompilationPath list) by reflection:
// `internal` is a path to the assembly root, `private` the path of the enclosing module/type.
let accPaths (a: FSharpAccessibility) =
    // the TypedTree Accessibility prints as "private <assembly>/<path>" per CompilationPath
    try
        let bf = Reflection.BindingFlags.NonPublic ||| Reflection.BindingFlags.Instance
        let f = a.GetType().GetFields(bf) |> Array.find (fun f -> f.FieldType.Name = "Accessibility")
        let text = sprintf "%O" (f.GetValue a)
        text.Split([| ';'; ',' |]) |> Array.toList |> List.map (fun p -> let i = p.LastIndexOf '/' in if i < 0 then "?" + p else p.Substring(i + 1).Trim([| ' '; ']' |]))
    with e -> [ "?" + e.Message ]
let acc (a: FSharpAccessibility) =
    if a.IsPublic then "public"
    else
        match accPaths a with
        | [ "" ] -> "internal"
        | ps -> "private(" + String.Join("|", ps) + ")"
let attrs (xs: seq<FSharpAttribute>) =
    xs |> Seq.choose (fun a -> try Some (a.AttributeType.DisplayName + (if a.ConstructorArguments.Count > 0 then "(" + String.Join(",", a.ConstructorArguments |> Seq.map (fun (_, v) -> sprintf "%A" v)) + ")" else "")) with _ -> None)
       |> Seq.filter (fun n -> not (n.StartsWith "CompilationMapping" || n.StartsWith "CompilationArgumentCounts" || n.StartsWith "CompilationSourceName" || n.StartsWith "Serializable" || n.StartsWith "DebuggerDisplay"))
       |> Seq.sort |> String.concat ";"
let kind (e: FSharpEntity) =
    if e.IsFSharpModule then "module" elif e.IsFSharpUnion then "union" elif e.IsFSharpRecord then "record"
    elif e.IsFSharpExceptionDeclaration then "exception" elif e.IsFSharpAbbreviation then "abbrev"
    elif e.IsInterface then "interface" elif e.IsEnum then "enum" elif e.IsDelegate then "delegate"
    elif e.IsValueType then "struct" elif e.IsNamespace then "namespace" else "class"
let lines = Collections.Generic.List<string>()
let emit (s: string) = lines.Add s
let rec walk (prefix: string) (e: FSharpEntity) =
    let n = match e.TryFullName with Some f -> f | None -> prefix + e.LogicalName
    let gps = if e.GenericParameters.Count = 0 then "" else "<" + String.Join(",", e.GenericParameters |> Seq.map (fun g -> "'" + g.Name)) + ">"
    let baseT = match e.BaseType with Some b when not e.IsFSharpModule -> " : " + fmt b | _ -> ""
    let ifs = if e.IsFSharpModule then "" else e.DeclaredInterfaces |> Seq.map fmt |> Seq.sort |> String.concat "," |> fun s -> if s = "" then "" else " impl " + s
    let abbr = if e.IsFSharpAbbreviation then " = " + fmt e.AbbreviatedType else ""
    emit (sprintf "entity %s%s %s %s%s%s%s [%s] compiled=%s" n gps (kind e) (acc e.Accessibility) baseT ifs abbr (attrs e.Attributes) (defaultArg (try e.TryFullName with _ -> None) "?"))
    if e.IsFSharpUnion then
        for c in e.UnionCases do
            let fs = c.Fields |> Seq.map (fun f -> f.Name + ":" + fmt f.FieldType) |> String.concat " * "
            emit (sprintf "case %s.%s of %s %s" n c.Name fs (acc c.Accessibility))
    if e.IsFSharpRecord || e.IsFSharpExceptionDeclaration || (e.IsClass && not e.IsFSharpModule) || e.IsValueType then
        for f in e.FSharpFields do
            emit (sprintf "field %s.%s : %s%s %s%s" n f.Name (fmt f.FieldType) (if f.IsMutable then " mutable" else "") (acc f.Accessibility) (if f.IsStatic then " static" else ""))
    for m in e.MembersFunctionsAndValues do
      // Members the compiler synthesized (union case testers IsXxx: recent compilers pickle them into
      // the signature data, F# 2.0 did not) are not part of the source-level signature; skip them.
      if not (m.Attributes |> Seq.exists (fun a -> try a.AttributeType.DisplayName = "CompilerGeneratedAttribute" with _ -> false)) then
        let inl = match m.InlineAnnotation with FSharpInlineAnnotation.AlwaysInline -> " inline" | FSharpInlineAnnotation.NeverInline -> " noinline" | _ -> ""
        let k = if m.IsActivePattern then "activepattern" elif m.IsProperty then "property" elif m.IsConstructor then "ctor" elif m.IsMember then (if m.IsInstanceMember then "member" else "static-member") elif m.IsMutable then "val-mutable" else "val"
        let ov = if m.IsOverrideOrExplicitInterfaceImplementation then " override" elif m.IsDispatchSlot then " abstract" else ""
        let cn = try m.CompiledName with _ -> "?"
        let cps = try m.CurriedParameterGroups |> Seq.map (fun g -> g.Count |> string) |> String.concat "," with _ -> "?"
        emit (sprintf "%s %s.%s : %s %s%s%s args=[%s] compiled=%s [%s]" k n m.DisplayName (fmt m.FullType) (acc m.Accessibility) inl ov cps cn (attrs m.Attributes))
    for ne in e.NestedEntities do walk (n + ".") ne
for e in asm.Contents.Entities do walk ((match e.Namespace with Some ns -> ns + "." | None -> "")) e
for l in (lines |> Seq.sort |> Seq.toArray |> Array.sortWith (fun a b -> String.CompareOrdinal(a, b))) do printfn "%s" l
eprintfn "# %s: %d lines" targetName lines.Count
try Directory.Delete(tmp, true) with _ -> ()
