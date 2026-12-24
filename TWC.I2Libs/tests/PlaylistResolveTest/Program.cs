// PlaylistResolveTest: run by tests/PlaylistResolveTest (see the .csproj/README).
// Stages, for "orig" (the unit's TWC.I2Libs.dll) and "rebuilt" (src\TWC.I2Libs build), a scratch root
// holding the unit's i2 content and scene metadata, then in each side's AppDomain stores a synthetic
// fixture for the primary location (Jefferson, OR: USOR0175 / coopId 72694013 / primTecci T72694013)
// and builds flavor domestic/ldlE with PlaylistBuilder:
//   * no weather records: the Main window has only back/static MoonPhases, no Now;
//   * with CurrentObservations + DailyForecast + HourlyForecast + ClimatologyRecord + DerivedAlmanacRecord:
//     the Main window has the data-driven LDL products and populated LocalObs/LocalDailyFcst/LocalHourlyFcst
//     refs (temp 53 / wx Sunny, tempHigh 66 / tempLow 38, hourly temp 50, climo avgHigh 62).
// The summaries of the two sides must match; exit code 0 only when every check passes.
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Xml;

public interface IWorker
{
    string Init(string side, string root, string viz);
    string Run(bool withData);
}

static class Program
{
    static string Opt(string[] a, string n, string d) { int i = Array.IndexOf(a, n); return i >= 0 && i + 1 < a.Length ? a[i + 1] : d; }

    static void Guard(string dir)
    {
        string full = Path.GetFullPath(dir).ToUpperInvariant();
        if (new[] { "C:", "E:", "F:", "I:", "K:" }.Any(d => full.StartsWith(d)))
            throw new InvalidOperationException("refusing to write under " + dir + " (originals are read-only; C: is full)");
    }

    static int Main(string[] args)
    {
        string here = Path.GetDirectoryName(typeof(Program).Assembly.Location);
        string repo = Path.GetFullPath(Path.Combine(here, @"..\..\..\..\.."));
        string unit = Opt(args, "--unit", "I:").TrimEnd('\\');
        string unitI2 = unit + @"\Program Files (x86)\TWC\i2";
        string origBin = Opt(args, "--orig-bin", unitI2);
        string rebuiltBin = Opt(args, "--rebuilt-bin", Path.Combine(repo, @"src\TWC.I2Libs\bin\x86\Release\net40"));
        string work = Opt(args, "--work", @"G:\OS2-stage\TWC.I2Libs-PlaylistResolveTest");
        string content = Opt(args, "--content", unitI2);
        string vizSrc = Opt(args, "--viz-src", unit + @"\Program Files (x86)\vizrt\viz");
        Guard(work);
        if (!File.Exists(Path.Combine(rebuiltBin, "TWC.I2Libs.dll")))
        {
            Console.Error.WriteLine("no rebuilt TWC.I2Libs.dll in " + rebuiltBin + " (build src/TWC.I2Libs first)");
            return 2;
        }
        if (!File.Exists(Path.Combine(unitI2, "TWC.I2Libs.dll")))
        {
            Console.Error.WriteLine("no unit i2 folder at " + unitI2);
            return 2;
        }

        string viz = Path.Combine(work, "viz");
        StageViz(vizSrc, viz);

        var sides = new[] { new[] { "orig", origBin }, new[] { "rebuilt", rebuiltBin } };
        var workers = new List<IWorker>();
        var impl = new List<string>();
        foreach (var sd in sides)
        {
            string name = sd[0], srcBin = sd[1];
            string sideDir = Path.Combine(work, name), bin = Path.Combine(sideDir, "bin"), root = Path.Combine(sideDir, "root");
            Reset(sideDir);
            Directory.CreateDirectory(bin);
            if (name == "orig")
            {
                foreach (var f in Directory.GetFiles(origBin, "*.dll")) File.Copy(f, Path.Combine(bin, Path.GetFileName(f)), true);
            }
            else
            {
                // unit DLLs except TWC.I2Libs, then the rebuilt build output over the top
                foreach (var f in Directory.GetFiles(origBin, "*.dll"))
                {
                    string fn = Path.GetFileName(f);
                    if (fn.Equals("TWC.I2Libs.dll", StringComparison.OrdinalIgnoreCase)) continue;
                    File.Copy(f, Path.Combine(bin, fn), true);
                }
                foreach (var f in Directory.GetFiles(srcBin, "*.dll")) File.Copy(f, Path.Combine(bin, Path.GetFileName(f)), true);
            }
            var natives = new[]
            {
                Tuple.Create("imagesmooth2.dll", Path.Combine(origBin, "imagesmooth2.dll")),
                Tuple.Create("FreeImage.dll", Path.Combine(origBin, "FreeImage.dll")),
                Tuple.Create("shapelib.dll", Path.Combine(origBin, "shapelib.dll")),
                Tuple.Create("sapi.dll", Path.Combine(origBin, "sapi.dll")),
                Tuple.Create("libtsii.dll", Path.Combine(unit, @"Windows\SysWOW64\libtsii.dll")),
                Tuple.Create("libtsii-hd.dll", Path.Combine(unit, @"Windows\SysWOW64\libtsii-hd.dll")),
                Tuple.Create("libtsii-jr.dll", Path.Combine(unit, @"Windows\SysWOW64\libtsii-jr.dll")),
                Tuple.Create("msvcr100d.dll", Path.Combine(unit, @"Windows\SysWOW64\msvcr100d.dll")),
                Tuple.Create("msvcp100d.dll", Path.Combine(unit, @"Windows\SysWOW64\msvcp100d.dll")),
            };
            foreach (var n in natives)
                if (!File.Exists(Path.Combine(bin, n.Item1)) && File.Exists(n.Item2)) File.Copy(n.Item2, Path.Combine(bin, n.Item1));
            foreach (var f in Directory.GetFiles(here).Where(f => Path.GetFileName(f).StartsWith("PlaylistResolveTest.", StringComparison.OrdinalIgnoreCase)))
                File.Copy(f, Path.Combine(bin, Path.GetFileName(f)), true);
            foreach (var d in new[] { "Managed", "Config", "Xsd", "Xsl", "XslDataProcessors", "System" })
                CopyDir(Path.Combine(content, d), Path.Combine(root, d));
            Directory.CreateDirectory(Path.Combine(root, @"Data\DAL"));
            var setup = new AppDomainSetup { ApplicationBase = bin, ConfigurationFile = Path.Combine(bin, "PlaylistResolveTest.exe.config") };
            var domain = AppDomain.CreateDomain("side-" + name, null, setup);
            var w = (IWorker)domain.CreateInstanceAndUnwrap(typeof(Program).Assembly.FullName, "Worker");
            impl.Add(name + ": " + w.Init(name, root, viz));
            workers.Add(w);
        }
        Directory.SetCurrentDirectory(work);

        int failures = 0;
        var summaries = new List<string>();
        foreach (var side in new[] { 0, 1 })
        {
            string name = sides[side][0];
            string emptyXml = workers[side].Run(false);
            string dataXml = workers[side].Run(true);
            var empty = Summarize(emptyXml);
            var data = Summarize(dataXml);
            summaries.Add(empty + "\n--\n" + data);
            Console.WriteLine("=== " + name);
            Console.WriteLine("no-data  : " + empty);
            Console.WriteLine("with-data: " + data);

            if (name == "rebuilt" || name == "orig")
            {
                // negative control: with no weather records the Main window only has MoonPhases
                if (!empty.ok || !empty.scenePaths.Contains("MoonPhases"))
                { Console.WriteLine("FAIL " + name + ": no-data playlist has no MoonPhases: " + empty.error); failures++; }
                if (empty.scenePaths.Contains("Now"))
                { Console.WriteLine("FAIL " + name + ": no-data playlist unexpectedly has Now"); failures++; }

                // positive: data present -> product scenes and populated refs
                if (!data.ok) { Console.WriteLine("FAIL " + name + ": with-data playlist failed: " + data.error); failures++; }
                else
                {
                    foreach (var want in new[] { "Now", "HourlyForecast", "NightForecast", "1DayForecast", "MoonSun" })
                        if (!data.scenePaths.Contains(want)) { Console.WriteLine("FAIL " + name + ": with-data playlist missing product " + want); failures++; }
                    CheckField(name, data, "LocalObs.temp", "53", ref failures);
                    CheckField(name, data, "LocalObs.wx", "Sunny", ref failures);
                    CheckField(name, data, "LocalDailyFcst.tempHigh", "66", ref failures);
                    CheckField(name, data, "LocalDailyFcst.tempLow", "38", ref failures);
                    CheckField(name, data, "LocalHourlyFcst.temp", "50", ref failures);
                    CheckField(name, data, "LocalObs.climoAvgHigh", "62", ref failures);
                }
            }
        }
        if (summaries[0] != summaries[1])
        {
            Console.WriteLine("FAIL: original and rebuilt playlist summaries differ");
            failures++;
        }
        else Console.WriteLine("original == rebuilt summary: match");
        Console.WriteLine(failures == 0 ? "PASS" : ("FAIL (" + failures + ")"));
        return failures == 0 ? 0 : 1;
    }

    static void CheckField(string side, Summary s, string key, string expected, ref int failures)
    {
        string actual;
        if (!s.fields.TryGetValue(key, out actual))
        {
            Console.WriteLine("FAIL " + side + ": field " + key + " not present (wanted " + expected + ")");
            failures++;
        }
        else if (actual != expected)
        {
            Console.WriteLine("FAIL " + side + ": field " + key + " = '" + actual + "' (wanted '" + expected + "')");
            failures++;
        }
    }

    sealed class Summary
    {
        public bool ok;
        public string error = "";
        public SortedSet<string> scenePaths = new SortedSet<string>(StringComparer.Ordinal);
        public SortedDictionary<string, string> fields = new SortedDictionary<string, string>(StringComparer.Ordinal);
        public override string ToString()
        {
            if (!ok) return "ERROR " + error;
            return "scenes=[" + string.Join(",", scenePaths.ToArray()) + "] fields={" +
                   string.Join(",", fields.Select(kv => kv.Key + "=" + kv.Value).ToArray()) + "}";
        }
    }

    static Summary Summarize(string xml)
    {
        var s = new Summary();
        if (string.IsNullOrEmpty(xml) || xml == "null") { s.error = "null playlist"; return s; }
        if (xml.StartsWith("EXC ")) { s.error = xml; return s; }
        try
        {
            var doc = new XmlDocument();
            doc.LoadXml(xml);
            var w2 = doc.SelectSingleNode("LoadPlaylist/Window[@id='2']");
            if (w2 == null) { s.error = "no Window id=2"; return s; }
            s.ok = true;
            foreach (XmlElement scene in w2.SelectNodes("Scenes/Scene"))
            {
                string path = scene.GetAttribute("path");
                s.scenePaths.Add(path.Substring(path.LastIndexOf('\\') + 1));
                foreach (XmlElement r in scene.SelectNodes("Refs/Ref"))
                {
                    string type = r.GetAttribute("type");
                    if (type == "LocalObs")
                    {
                        foreach (var f in new[] { "temp", "wx", "skyIconCode", "climoAvgHigh" })
                            AddField(s, type, r, f);
                    }
                    else if (type == "LocalDailyFcst")
                    {
                        foreach (var f in new[] { "tempHigh", "tempLow", "shortFcst" })
                            AddField(s, type, r, f);
                    }
                    else if (type == "LocalHourlyFcst")
                    {
                        foreach (var f in new[] { "temp", "skyIconCode" })
                            AddField(s, type, r, f);
                    }
                }
            }
            return s;
        }
        catch (Exception e) { s.error = e.GetType().Name + ": " + e.Message; return s; }
    }

    static void AddField(Summary s, string type, XmlElement refNode, string field)
    {
        XmlNode n = refNode.SelectSingleNode(type + "/" + field);
        string key = type + "." + field;
        string v = n == null ? "" : n.InnerText;
        // The Main window repeats products; keep the first non-empty value for a key.
        if (!s.fields.ContainsKey(key)) s.fields[key] = v;
        else if (s.fields[key].Length == 0 && v.Length > 0) s.fields[key] = v;
    }

    static void StageViz(string vizSrc, string viz)
    {
        string marker = Path.Combine(viz, "staged.txt");
        if (File.Exists(marker)) return;
        Reset(viz);
        string scene = Path.Combine(vizSrc, @"data\scene");
        if (Directory.Exists(scene))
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
        Directory.CreateDirectory(viz);
        File.WriteAllText(marker, "scene xml copies + empty .peak / audio placeholders from " + vizSrc + "\r\n");
    }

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
}
