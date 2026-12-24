// FSharpLibCompare: behavioural comparison of the original and the rebuilt TWC.I2FSharpLib.dll.
//
//   FSharpLibCompare.exe compare [--unit I:] [--rebuilt DLL] [--dal DIR] [--work DIR] [--max N] [--filter P1,P2]
//
// Stages under --work (default G:\OS2-stage\TWC.I2FSharpLib-tests) per side: bin = every DLL of
// <unit>\Program Files (x86)\TWC\i2 (rebuilt side: TWC.I2FSharpLib.dll replaced by --rebuilt) + this program;
// root = a copy of the unit's i2 content (Managed, Config, Xsd, Xsl, XslDataProcessors, System) and the DAL
// snapshot made by TWC.I2Libs/tests/I2LibsCompare/stage_dal.py. Config.RootPath of each side points at its
// root. Cases run in lockstep (orig then rebuilt); a differing case is re-run up to twice (clock).
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;
using System.Threading;
using System.Xml;
using Microsoft.FSharp.Core;
using TWC.Util.Logging;
using IConfig = TWC.I2.Util.Config;

public interface IWorker { string Init(string side, string root); string[] ListCases(); string Run(string id); }

static class Program
{
    static string Opt(string[] a, string n, string d) { int i = Array.IndexOf(a, n); return i >= 0 && i + 1 < a.Length ? a[i + 1] : d; }

    static int Main(string[] args)
    {
        if (args.Length == 0 || args[0] != "compare") { Console.Error.WriteLine("usage: FSharpLibCompare compare [--unit I:] [--rebuilt DLL] [--dal DIR] [--work DIR] [--max N] [--filter P1,P2]"); return 2; }
        string here = Path.GetDirectoryName(typeof(Program).Assembly.Location);
        string repo = Path.GetFullPath(Path.Combine(here, @"..\..\..\..\.."));
        string unit = Opt(args, "--unit", "I:").TrimEnd('\\');
        string unitI2 = unit + @"\Program Files (x86)\TWC\i2";
        string rebuilt = Opt(args, "--rebuilt", Path.Combine(repo, @"src\TWC.I2FSharpLib\bin\Release\net40\TWC.I2FSharpLib.dll"));
        string dal = Opt(args, "--dal", @"G:\OS2-stage\TWC.I2Libs-tests-745\dal-snapshot");
        string work = Opt(args, "--work", @"G:\OS2-stage\TWC.I2FSharpLib-tests");
        string[] filter = Opt(args, "--filter", "").Split(new[] { ',' }, StringSplitOptions.RemoveEmptyEntries);
        Environment.SetEnvironmentVariable("FSLIBCOMPARE_MAX", Opt(args, "--max", "400"));
        string full = Path.GetFullPath(work).ToUpperInvariant();
        if (new[] { "C:", "E:", "F:", "I:", "K:" }.Any(d => full.StartsWith(d))) throw new InvalidOperationException("refusing to write under " + work);
        if (!Directory.Exists(dal)) { Console.Error.WriteLine("no DAL snapshot at " + dal + " (TWC.I2Libs/tests/I2LibsCompare/stage_dal.py)"); return 2; }

        var workers = new List<IWorker>(); var impl = new List<string>();
        foreach (var side in new[] { "orig", "rebuilt" })
        {
            string sd = Path.Combine(work, side), bin = Path.Combine(sd, "bin"), root = Path.Combine(sd, "root");
            Console.WriteLine("staging " + side + " ...");
            if (Directory.Exists(sd)) Directory.Delete(sd, true);
            Directory.CreateDirectory(bin);
            foreach (var f in Directory.GetFiles(unitI2, "*.dll")) File.Copy(f, Path.Combine(bin, Path.GetFileName(f)));
            foreach (var n in new[] { "libtsii.dll", "libtsii-hd.dll", "libtsii-jr.dll", "msvcr100d.dll", "msvcp100d.dll" })
                if (File.Exists(Path.Combine(unit + @"\Windows\SysWOW64", n))) File.Copy(Path.Combine(unit + @"\Windows\SysWOW64", n), Path.Combine(bin, n), true);
            if (side == "rebuilt") File.Copy(rebuilt, Path.Combine(bin, "TWC.I2FSharpLib.dll"), true);
            foreach (var f in Directory.GetFiles(here).Where(f => Path.GetFileName(f).StartsWith("FSharpLibCompare.", StringComparison.OrdinalIgnoreCase)))
                File.Copy(f, Path.Combine(bin, Path.GetFileName(f)), true);
            foreach (var d in new[] { "Managed", "Config", "Xsd", "Xsl", "XslDataProcessors", "System" })
                CopyDir(Path.Combine(unitI2, d), Path.Combine(root, d));
            CopyDir(dal, Path.Combine(root, @"Data\DAL"));
            var setup = new AppDomainSetup { ApplicationBase = bin, ConfigurationFile = Path.Combine(bin, "FSharpLibCompare.exe.config") };
            var dom = AppDomain.CreateDomain("side-" + side, null, setup);
            var w = (IWorker)dom.CreateInstanceAndUnwrap(typeof(Program).Assembly.FullName, "Worker");
            impl.Add(side + ": " + w.Init(side, root));
            workers.Add(w);
        }
        Directory.SetCurrentDirectory(work);
        var ids = workers[0].ListCases();
        if (!ids.SequenceEqual(workers[1].ListCases())) { Console.Error.WriteLine("case lists differ"); return 2; }
        if (filter.Length > 0) ids = ids.Where(id => filter.Any(p => id.StartsWith(p, StringComparison.Ordinal))).ToArray();
        var outs = new[] { new StreamWriter(Path.Combine(work, "orig.txt"), false, new UTF8Encoding(false)), new StreamWriter(Path.Combine(work, "rebuilt.txt"), false, new UTF8Encoding(false)) };
        var stats = new SortedDictionary<string, int[]>(StringComparer.Ordinal); var shown = new List<string>();
        foreach (var id in ids)
        {
            string g = id.Contains('/') ? id.Substring(0, id.IndexOf('/', id.IndexOf('/') + 1) > 0 ? id.IndexOf('/', id.IndexOf('/') + 1) : id.Length) : id;
            if (!stats.TryGetValue(g, out var st)) stats[g] = st = new int[5];
            st[0]++;
            string a = workers[0].Run(id), b = workers[1].Run(id); int tries = 0;
            while (a != b && tries < 2) { tries++; a = workers[0].Run(id); b = workers[1].Run(id); }
            if (a == b) { if (tries == 0) st[1]++; else st[2]++; } else { st[3]++; if (shown.Count < 20) shown.Add("=== " + id + "\n--- orig\n" + a + "\n--- rebuilt\n" + b); }
            st[4] += a.Count(c => c == '\n') + 1;
            outs[0].WriteLine("=== " + id); outs[0].WriteLine(a); outs[1].WriteLine("=== " + id); outs[1].WriteLine(b);
        }
        foreach (var o in outs) o.Dispose();
        foreach (var l in impl) Console.WriteLine("#! " + l);
        foreach (var s in shown) Console.WriteLine(s);
        Console.WriteLine("| group | cases | identical | matched on retry | differ | result lines |\n|---|---:|---:|---:|---:|---:|");
        int[] t = new int[5];
        foreach (var kv in stats) { Console.WriteLine($"| {kv.Key} | {kv.Value[0]} | {kv.Value[1]} | {kv.Value[2]} | {kv.Value[3]} | {kv.Value[4]} |"); for (int i = 0; i < 5; i++) t[i] += kv.Value[i]; }
        Console.WriteLine($"| **total** | {t[0]} | {t[1]} | {t[2]} | {t[3]} | {t[4]} |");
        return t[3] == 0 ? 0 : 1;
    }

    static void CopyDir(string src, string dst)
    {
        if (!Directory.Exists(src)) return;
        foreach (var d in Directory.GetDirectories(src, "*", SearchOption.AllDirectories)) Directory.CreateDirectory(dst + d.Substring(src.Length));
        Directory.CreateDirectory(dst);
        foreach (var f in Directory.GetFiles(src, "*", SearchOption.AllDirectories)) File.Copy(f, dst + f.Substring(src.Length), true);
    }
}

public class Worker : MarshalByRefObject, IWorker
{
    static readonly List<string> logLines = new List<string>();
    sealed class Capture : Log.IHandler
    {
        public Log.EntryType LogLevel { get; set; } = Log.EntryType.Debug;
        public bool UseForLogFailures { get; set; }
        public bool WillLogEntry(Log.EntryType level) => true;
        public void Write(XmlDocument doc)
        {
            string text = string.Join("\n", doc.DocumentElement.InnerText.Split('\n').Where(l => !l.TrimStart().StartsWith("at ") && !l.Contains("--- End of")).Select(l => l.TrimEnd('\r')).ToArray());
            lock (logLines) logLines.Add(doc.DocumentElement.Name + ": " + text);
        }
    }

    // processor input types of StoreData.getProcessors (others fall through to a plain Add)
    static readonly string[] InputTypes = { "ACRecord", "BERecord", "DDRecord", "DFRecord", "ESRecord", "IDRecord", "MORecord", "WMRecord", "TFRecord", "TNRecord", "HTRecord", "AdDecisionRecord", "AirportDelays", "CurrentObservations", "DailyForecast", "HourlyForecast", "AirQuality" };
    readonly SortedDictionary<string, Func<string>> cases = new SortedDictionary<string, Func<string>>(StringComparer.Ordinal);
    Assembly fs; string bin; string root;

    public override object InitializeLifetimeService() => null;

    public string Init(string side, string root)
    {
        var en = System.Globalization.CultureInfo.GetCultureInfo("en-US");
        Thread.CurrentThread.CurrentCulture = en; Thread.CurrentThread.CurrentUICulture = en;
        Log.ClearHandlers(); Log.DefaultHandler = new Capture(); Log.SetLogLevel(Log.EntryType.Debug);
        Log.SetErrorProcessingMode(Log.ErrorProcessingMode.Continue);
        Log.SetTimeStampEntry(false); Log.SetProcessEntry(false); Log.SetThreadEntry(false);
        IConfig.RootPath = root;
        IConfig.Platform = IConfig.HeadendProvisionEnum.I2XD;
        IConfig.HeadendProvisionType = IConfig.HeadendProvisionEnum.I2XD;
        this.root = root;
        bin = AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\');
        fs = Assembly.LoadFrom(Path.Combine(bin, "TWC.I2FSharpLib.dll"));
        Build(int.Parse(Environment.GetEnvironmentVariable("FSLIBCOMPARE_MAX") ?? "400"));
        using (var sha = SHA256.Create())
            return fs.Location + " sha256 " + BitConverter.ToString(sha.ComputeHash(File.ReadAllBytes(fs.Location))).Replace("-", "").ToLowerInvariant();
    }

    public string[] ListCases() => cases.Keys.ToArray();

    public string Run(string id)
    {
        lock (logLines) logLines.Clear();
        string r;
        try { r = cases[id](); } catch (Exception e) { r = "EXC " + Unwrap(e); }
        lock (logLines) if (logLines.Count > 0) r += "\nlog:\n" + string.Join("\n", logLines.ToArray());
        return r;
    }

    static string Unwrap(Exception e) { while (e is TargetInvocationException && e.InnerException != null) e = e.InnerException; return e.GetType().FullName + ": " + e.Message; }

    void Build(int max)
    {
        foreach (TWC.I2.JobFactory.JobSecurityLevel lvl in Enum.GetValues(typeof(TWC.I2.JobFactory.JobSecurityLevel)))
        {
            var l = lvl;
            cases["jobfactory/" + l] = () => TWC.I2.JobFactory.JobFactoryReflection.Document(new List<string> { fs.Location }, null, l).OuterXml.Replace(fs.Location, "<bin>\\TWC.I2FSharpLib.dll");
        }
        var storeData = fs.GetType("TWC.I2.FS.StoreData", true);
        var getProcessors = storeData.GetMethod("getProcessors", BindingFlags.Static | BindingFlags.NonPublic | BindingFlags.Public).MakeGenericMethod(typeof(XmlElement));
        var storeDataJob = storeData.GetMethod("storeData", BindingFlags.Static | BindingFlags.Public | BindingFlags.NonPublic, null, new[] { typeof(TWC.Util.JobProcessor.JobContext), typeof(string) }, null);
        if (storeDataJob != null)
        {
            AddStoreDataCase("storedata/empty-tides", "<Data type=\"TidesForecast\"></Data>");
            AddStoreDataCase("storedata/empty-pollen", "<Data type=\"PollenObs\"></Data>");
            // non-empty control: a plain pass-through record type (getProcessors default) must store and log its timing
            AddStoreDataCase("storedata/valid-mapping", "<Data type=\"Mapping\"><Mapping id=\"test\" name=\"FSharpLibCompareMapping\"><Entry key=\"x\"><DayIcon>d</DayIcon></Entry></Mapping></Data>");
        }
        var ctxType = fs.GetType("TWC.I2.FS.DataProcessor+ProcessingContext", true);
        using (var dal = new TWC.I2.Util.DataAccess.DataAccessLayer())
        {
            foreach (var type in InputTypes)
            {
                List<string> keys;
                try { keys = dal.GetDataKeysList(type); } catch { continue; }
                if (keys == null) continue;
                keys.Sort(StringComparer.Ordinal);
                int step = Math.Max(1, keys.Count / max);
                for (int i = 0; i < keys.Count; i += step)
                {
                    string t = type, k = keys[i];
                    cases["dp/" + t + "/" + k] = () =>
                    {
                        XmlDocument doc;
                        using (var d = new TWC.I2.Util.DataAccess.DataAccessLayer()) doc = d.Get(t, k);
                        if (doc == null) return "no record";
                        var elems = doc.DocumentElement.Name == t ? new List<XmlElement> { doc.DocumentElement } : doc.DocumentElement.ChildNodes.OfType<XmlElement>().ToList();
                        var procs = (System.Collections.IEnumerable)getProcessors.Invoke(null, new object[] { t });
                        var sb = new StringBuilder();
                        using (var d = new TWC.I2.Util.DataAccess.DataAccessLayer())
                        {
                            var ctx = Activator.CreateInstance(ctxType, d, t);
                            int pi = 0;
                            foreach (var p in procs)
                            {
                                foreach (var el in elems)
                                {
                                    sb.Append("proc ").Append(pi).Append(' ').Append(el.Name).Append('\n');
                                    try
                                    {
                                        var f1 = p.GetType().GetMethod("Invoke", new[] { ctxType }).Invoke(p, new[] { ctx });
                                        var acts = (System.Collections.IEnumerable)f1.GetType().GetMethod("Invoke", new[] { typeof(XmlElement) }).Invoke(f1, new object[] { el.Clone() });
                                        foreach (var a in acts) sb.Append(DumpAction(a)).Append('\n');
                                    }
                                    catch (Exception e) { sb.Append("EXC ").Append(Unwrap(e)).Append('\n'); }
                                }
                                pi++;
                            }
                        }
                        return sb.ToString();
                    };
                }
            }
        }
    }

    // StoreData.storeData (the job entry point) on a document written to the side's own root: the
    // result is the exception text, or "ok"; the timing log line of a successful call is dropped
    // (its TimeSpans differ between runs). Pins the empty-document behaviour of the original.
    void AddStoreDataCase(string id, string xml)
    {
        var m = fs.GetType("TWC.I2.FS.StoreData", true).GetMethod("storeData", BindingFlags.Static | BindingFlags.Public | BindingFlags.NonPublic, null, new[] { typeof(TWC.Util.JobProcessor.JobContext), typeof(string) }, null);
        cases[id] = () =>
        {
            string dir = Path.Combine(root, "Volatile", "storedata-test");
            Directory.CreateDirectory(dir);
            string file = Path.Combine(dir, id.Replace('/', '_') + ".i2m");
            File.WriteAllText(file, xml);
            var sb = new StringBuilder();
            try
            {
                m.Invoke(null, new object[] { new TWC.Util.JobProcessor.JobContext(), file });
                sb.Append("ok");
            }
            catch (Exception e) { sb.Append("EXC ").Append(Unwrap(e)); }
            lock (logLines) logLines.Clear();
            return sb.ToString();
        };
    }

    static string DumpAction(object a)
    {
        var t = a.GetType();
        var sb = new StringBuilder(t.Name);
        foreach (var p in t.GetProperties(BindingFlags.Public | BindingFlags.Instance).Where(p => p.Name.StartsWith("Item")).OrderBy(p => p.Name, StringComparer.Ordinal))
        {
            var v = p.GetValue(a, null);
            sb.Append(" | ").Append(v is XmlNode n ? n.OuterXml : Convert.ToString(v));
        }
        return sb.ToString();
    }
}
