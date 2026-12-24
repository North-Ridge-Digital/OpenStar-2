// I2LibsCompare: behavioural comparison of the original and the rebuilt TWC.I2Libs.dll.
//
//   I2LibsCompare.exe compare [--unit DRIVE] [--orig-bin DIR] [--rebuilt-bin DIR] [--work DIR] [--content DIR]
//                             [--dal DIR] [--viz-src DIR] [--filter PREFIX[,PREFIX...]] [--max-show N]
//
// Stages, under --work (default G:\OS2-stage\TWC.I2Libs-tests-745), for each side ("orig", "rebuilt"):
// --unit: the mounted unit (default I:, the i2xD unit with i2 7.4.5; E: = the 2016 i2Jr unit with 7.1.0).
//   <side>\bin   the side's binaries (orig: every DLL of <unit>\Program Files (x86)\TWC\i2; rebuilt: the
//                build output of src\TWC.I2Libs, i.e. TWC.I2Libs + rebuilt sibling assemblies + the
//                unmodified third-party DLLs) plus this program; no PDBs (no file/line in messages);
//   <side>\root  a fresh copy of the unit's content (G:\OS2\I2Content\i2: Managed, Config, Xsd, Xsl,
//                XslDataProcessors, System), the DAL snapshot made by stage_dal.py (Data\DAL) and
//                the unit's Data\Image; I2Common's Config.RootPath points here, so every write lands here;
//   viz          scene stubs for Config.VizRoot: the unit's *_SceneRefs.xml / *_SceneLayout.xml and
//                empty .peak files (DynamicPlaylistEngine only tests that a .peak exists), and the
//                names (empty files) of viz\data\audio for LocalMultipleClipAudio.
// It then creates one AppDomain per side (ApplicationBase = <side>\bin), runs the same Worker
// cases in both, in lockstep (orig then rebuilt, case by case, so wall-clock dependent data is
// computed at the same moment), and compares the text. A case that differs in a group that reads
// the clock is re-run (both sides) up to twice; one that then matches counts as "matched on retry".
// Results: <work>\orig.txt, <work>\rebuilt.txt, summary on stdout. Exit 0 when nothing differs.
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;

public interface IWorker
{
    string Init(string side, string root, string viz);
    string[] ListCases();
    string Run(string id);
}

static class Program
{
    static string Unit = "I:";
    static string UnitI2 => Unit + @"\Program Files (x86)\TWC\i2";
    static string UnitSys => Unit + @"\Windows\SysWOW64";
    static readonly string[] ClockGroups = { "products", "aircheck", "playlist", "theme", "productconfig", "flavorconfig", "tz", "dal/system", "python", "vocal" };

    static int Main(string[] args)
    {
        if (args.Length >= 1 && args[0] == "compare") return Compare(args);
        Console.Error.WriteLine("usage: I2LibsCompare compare [--unit DRIVE] [--orig-bin DIR] [--rebuilt-bin DIR] [--work DIR] [--content DIR] [--dal DIR] [--viz-src DIR] [--filter P1,P2] [--max-show N]");
        return 2;
    }

    static string Opt(string[] args, string name, string def)
    {
        int i = Array.IndexOf(args, name);
        return i >= 0 && i + 1 < args.Length ? args[i + 1] : def;
    }

    static void Guard(string dir)
    {
        string full = Path.GetFullPath(dir).ToUpperInvariant();
        if (full.StartsWith("E:") || full.StartsWith("F:") || full.StartsWith("I:") || full.StartsWith("K:") || full.StartsWith("C:"))
            throw new InvalidOperationException("refusing to write under " + dir + " (originals are read-only; C: is full)");
    }

    static int Compare(string[] args)
    {
        Unit = Opt(args, "--unit", Unit).TrimEnd('\\');
        Environment.SetEnvironmentVariable("I2LIBSCOMPARE_UNIT_I2", UnitI2); // read by Worker (other AppDomains)
        string self = typeof(Program).Assembly.Location;
        string here = Path.GetDirectoryName(self);
        string repo = Path.GetFullPath(Path.Combine(here, @"..\..\..\..\.."));
        string origBin = Opt(args, "--orig-bin", UnitI2);
        string rebuiltBin = Opt(args, "--rebuilt-bin", Path.Combine(repo, @"src\TWC.I2Libs\bin\x86\Release\net40"));
        string work = Opt(args, "--work", @"G:\OS2-stage\TWC.I2Libs-tests-745");
        string content = Opt(args, "--content", UnitI2); // was ..\I2Content\i2 (the 7.1.0 unit's content)
        string dal = Opt(args, "--dal", Path.Combine(work, "dal-snapshot"));
        string vizSrc = Opt(args, "--viz-src", Unit + @"\Program Files (x86)\vizrt\viz");
        string[] filter = Opt(args, "--filter", "").Split(new[] { ',' }, StringSplitOptions.RemoveEmptyEntries);
        int maxShow = int.Parse(Opt(args, "--max-show", "30"));
        Guard(work);
        if (!Directory.Exists(dal)) { Console.Error.WriteLine("no DAL snapshot at " + dal + " (run stage_dal.py)"); return 2; }

        string viz = Path.Combine(work, "viz");
        StageViz(vizSrc, viz);

        var sides = new[] { new[] { "orig", origBin }, new[] { "rebuilt", rebuiltBin } };
        var workers = new List<IWorker>();
        var impl = new List<string>();
        foreach (var sd in sides)
        {
            string name = sd[0], srcBin = sd[1];
            string sideDir = Path.Combine(work, name), bin = Path.Combine(sideDir, "bin"), root = Path.Combine(sideDir, "root");
            Console.WriteLine($"staging {name} ...");
            Reset(sideDir);
            Directory.CreateDirectory(bin);
            foreach (var f in Directory.GetFiles(srcBin, "*.dll")) File.Copy(f, Path.Combine(bin, Path.GetFileName(f)));
            // native DLLs the build output does not carry. orig: the unit's (i2 dir, libtsii* from its
            // SysWOW64); rebuilt: the sibling repos' builds (SmoothInterface imagesmooth2, libtsii), else the unit's.
            // NOTE: a native DLL is loaded once per process by name, so whichever side loads it first
            // serves both domains (only matters for code that calls into it; see VERIFY.md).
            var natives = new[] {
                new[] { "imagesmooth2.dll", Path.Combine(UnitI2, "imagesmooth2.dll"), Path.Combine(repo, @"..\SmoothInterface\src\SmoothInterface\bin\Release\imagesmooth2.dll") },
                new[] { "FreeImage.dll", Path.Combine(UnitI2, "FreeImage.dll"), null },
                new[] { "shapelib.dll", Path.Combine(UnitI2, "shapelib.dll"), null },
                new[] { "sapi.dll", Path.Combine(UnitI2, "sapi.dll"), null },
                new[] { "libtsii.dll", UnitSys + @"\libtsii.dll", Path.Combine(repo, @"..\libtsii\bin\Release\libtsii.dll") },
                new[] { "libtsii-hd.dll", UnitSys + @"\libtsii-hd.dll", Path.Combine(repo, @"..\libtsii\bin\Release\libtsii-hd.dll") },
                new[] { "libtsii-jr.dll", UnitSys + @"\libtsii-jr.dll", Path.Combine(repo, @"..\libtsii\bin\Release\libtsii-jr.dll") },
                // the unit's libtsiinet/libtsii were linked against the VC10 *debug* CRT, present only on the unit
                new[] { "msvcr100d.dll", UnitSys + @"\msvcr100d.dll", null },
                new[] { "msvcp100d.dll", UnitSys + @"\msvcp100d.dll", null },
            };
            foreach (var n in natives)
            {
                if (File.Exists(Path.Combine(bin, n[0]))) continue;
                string src = name == "rebuilt" && n[2] != null && File.Exists(n[2]) ? Path.GetFullPath(n[2]) : n[1];
                if (File.Exists(src)) File.Copy(src, Path.Combine(bin, n[0]));
            }
            if (name == "rebuilt")
            {
                // assemblies not in the TWC.I2Libs build output but present in the unit's i2 folder
                // (TWC.I2FSharpLib is loaded by name by DataViewDescriptors\Py\*.include): taken from
                // the sibling rebuilt repos; any unit DLL still missing is taken from the unit and listed
                foreach (var sib in new[]
                {
                    @"..\TWC.I2FSharpLib\src\TWC.I2FSharpLib\bin\Release\net40\TWC.I2FSharpLib.dll",
                    @"..\TWC.Msg\src\TWC.Msg\bin\Release\net40\TWC.Msg.dll",
                    @"..\TWC.SE\src\TWC.SE.Build\bin\Release\net40\TWC.SE.Build.dll",
                    @"..\TWC.SE\src\TWC.SE.StarBundle\bin\Release\net40\TWC.SE.StarBundle.dll",
                })
                {
                    string sibPath = Path.GetFullPath(Path.Combine(repo, sib));
                    if (File.Exists(sibPath) && !File.Exists(Path.Combine(bin, Path.GetFileName(sibPath)))) File.Copy(sibPath, Path.Combine(bin, Path.GetFileName(sibPath)));
                }
                var fromUnit = new List<string>();
                foreach (var f in Directory.GetFiles(UnitI2, "*.dll"))
                    if (!File.Exists(Path.Combine(bin, Path.GetFileName(f)))) { File.Copy(f, Path.Combine(bin, Path.GetFileName(f))); fromUnit.Add(Path.GetFileName(f)); }
                Console.WriteLine("  rebuilt side: taken from the unit (not part of the TWC.I2Libs build): " + (fromUnit.Count == 0 ? "none" : string.Join(", ", fromUnit.ToArray())));
            }
            foreach (var f in Directory.GetFiles(here).Where(f => Path.GetFileName(f).StartsWith("I2LibsCompare.", StringComparison.OrdinalIgnoreCase)))
                File.Copy(f, Path.Combine(bin, Path.GetFileName(f)), true);
            foreach (var d in new[] { "Managed", "Config", "Xsd", "Xsl", "XslDataProcessors", "System" })
                CopyDir(Path.Combine(content, d), Path.Combine(root, d));
            CopyDir(dal, Path.Combine(root, @"Data\DAL"));
            CopyDir(Path.Combine(UnitI2, @"Data\Image"), Path.Combine(root, @"Data\Image"));

            var setup = new AppDomainSetup { ApplicationBase = bin, ConfigurationFile = Path.Combine(bin, "I2LibsCompare.exe.config") };
            var domain = AppDomain.CreateDomain("side-" + name, null, setup);
            // by name: the driver domain never loads Worker (it binds TWC.I2Libs, which only the side domains can resolve)
            var w = (IWorker)domain.CreateInstanceAndUnwrap(typeof(Program).Assembly.FullName, "Worker");
            impl.Add(name + ": " + w.Init(name, root, viz));
            workers.Add(w);
        }
        Directory.SetCurrentDirectory(work);

        var ids = workers[0].ListCases();
        var ids2 = workers[1].ListCases();
        if (!ids.SequenceEqual(ids2)) { Console.Error.WriteLine("case lists differ between sides"); return 2; }
        if (filter.Length > 0) ids = ids.Where(id => filter.Any(p => id.StartsWith(p, StringComparison.Ordinal))).ToArray();

        var outs = new[] { new StreamWriter(Path.Combine(work, "orig.txt"), false, new UTF8Encoding(false)), new StreamWriter(Path.Combine(work, "rebuilt.txt"), false, new UTF8Encoding(false)) };
        for (int s = 0; s < 2; s++) outs[s].WriteLine("#! " + impl[s]);
        var stats = new SortedDictionary<string, int[]>(StringComparer.Ordinal); // cases, identical, matched on retry, differ, lines
        var shown = new List<string>();
        int done = 0;
        var t0 = DateTime.Now;
        foreach (var id in ids)
        {
            string group = Group(id);
            if (!stats.TryGetValue(group, out var st)) stats[group] = st = new int[5];
            st[0]++;
            string a = workers[0].Run(id), b = workers[1].Run(id);
            int attempts = 0;
            while (a != b && attempts < 2 && ClockGroups.Any(g => id.StartsWith(g, StringComparison.Ordinal)))
            {
                attempts++;
                a = workers[0].Run(id);
                b = workers[1].Run(id);
            }
            if (a == b) { if (attempts == 0) st[1]++; else st[2]++; }
            else
            {
                st[3]++;
                if (shown.Count < maxShow) shown.Add(DiffText(id, a, b));
            }
            st[4] += a.Count(c => c == '\n') + 1;
            outs[0].WriteLine("=== " + id); outs[0].WriteLine(a);
            outs[1].WriteLine("=== " + id); outs[1].WriteLine(b);
            if (++done % 200 == 0) Console.WriteLine($"  {done}/{ids.Length} cases ({(DateTime.Now - t0).TotalSeconds:F0}s)");
        }
        foreach (var o in outs) o.Dispose();

        foreach (var l in impl) Console.WriteLine("#! " + l);
        foreach (var d in shown) Console.WriteLine(d);
        Console.WriteLine();
        Console.WriteLine("| group | cases | identical | matched on retry | differ | result lines |");
        Console.WriteLine("|---|---|---|---|---|---|");
        int[] tot = new int[5];
        foreach (var kv in stats)
        {
            Console.WriteLine($"| {kv.Key} | {kv.Value[0]} | {kv.Value[1]} | {kv.Value[2]} | {kv.Value[3]} | {kv.Value[4]} |");
            for (int i = 0; i < 5; i++) tot[i] += kv.Value[i];
        }
        Console.WriteLine($"| **total** | {tot[0]} | {tot[1]} | {tot[2]} | {tot[3]} | {tot[4]} |");
        Console.WriteLine($"compared {tot[0]} cases ({tot[4]} result lines): {tot[3]} differ; {(DateTime.Now - t0).TotalSeconds:F0}s");
        return tot[3] == 0 ? 0 : 1;
    }

    static string Group(string id)
    {
        int i = id.IndexOf('/');
        return i < 0 ? id : id.Substring(0, i);
    }

    static string DiffText(string id, string a, string b)
    {
        var la = a.Split('\n'); var lb = b.Split('\n');
        var sb = new StringBuilder("DIFF " + id);
        int shown = 0;
        for (int i = 0; i < Math.Max(la.Length, lb.Length) && shown < 6; i++)
        {
            string x = i < la.Length ? la[i] : "<eof>", y = i < lb.Length ? lb[i] : "<eof>";
            if (x == y) continue;
            shown++;
            int p = 0;
            while (p < x.Length && p < y.Length && x[p] == y[p]) p++;
            int from = Math.Max(0, p - 120);
            sb.Append($"\n  line {i + 1} at col {p}:\n  - ").Append(Cut(x, from)).Append("\n  + ").Append(Cut(y, from));
        }
        return sb.ToString();
    }

    static string Cut(string s, int from) => (from > 0 ? "..." : "") + (s.Length > from + 400 ? s.Substring(from, 400) + "..." : s.Substring(Math.Min(from, s.Length)));

    static void Reset(string dir)
    {
        Guard(dir);
        if (Directory.Exists(dir)) Directory.Delete(dir, true);
        Directory.CreateDirectory(dir);
    }

    static void CopyDir(string src, string dst)
    {
        Guard(dst);
        if (!Directory.Exists(src)) return;
        Directory.CreateDirectory(dst);
        foreach (var d in Directory.GetDirectories(src, "*", SearchOption.AllDirectories))
            Directory.CreateDirectory(dst + d.Substring(src.Length));
        foreach (var f in Directory.GetFiles(src, "*", SearchOption.AllDirectories))
            File.Copy(f, dst + f.Substring(src.Length), true);
    }

    static void StageViz(string vizSrc, string viz)
    {
        string marker = Path.Combine(viz, "staged.txt");
        if (File.Exists(marker)) return;
        Reset(viz);
        string scene = Path.Combine(vizSrc, @"data\scene");
        foreach (var f in Directory.GetFiles(scene, "*", SearchOption.AllDirectories))
        {
            string rel = f.Substring(scene.Length + 1), dst = Path.Combine(viz, @"data\scene", rel);
            if (f.EndsWith("_SceneRefs.xml", StringComparison.OrdinalIgnoreCase) || f.EndsWith("_SceneLayout.xml", StringComparison.OrdinalIgnoreCase))
            { Directory.CreateDirectory(Path.GetDirectoryName(dst)); File.Copy(f, dst); }
            else if (f.EndsWith(".peak", StringComparison.OrdinalIgnoreCase))
            { Directory.CreateDirectory(Path.GetDirectoryName(dst)); File.WriteAllBytes(dst, new byte[0]); }
        }
        string audio = Path.Combine(vizSrc, @"data\audio");
        if (Directory.Exists(audio))
            foreach (var f in Directory.GetFiles(audio, "*", SearchOption.AllDirectories))
            {
                string dst = Path.Combine(viz, @"data\audio", f.Substring(audio.Length + 1));
                Directory.CreateDirectory(Path.GetDirectoryName(dst));
                File.WriteAllBytes(dst, new byte[0]);
            }
        File.WriteAllText(marker, "scene xml copies + empty .peak / audio placeholders from " + vizSrc + "\r\n");
    }
}
