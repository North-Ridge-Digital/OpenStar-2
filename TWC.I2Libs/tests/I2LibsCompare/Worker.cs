// Worker: runs inside one side's AppDomain (ApplicationBase = that side's bin directory, so
// "TWC.I2Libs" and its dependencies resolve to either the original or the rebuilt binaries)
// and executes named cases against TWC.I2Libs. The driver (Program.cs) calls the two Workers
// in lockstep, case by case, and compares the returned text.
//
// Every case returns Dump.Of(result) followed by the log lines (TWC.Util Log) the call produced
// (Log level Debug, captured by a handler; stack traces removed), with the side's own paths
// replaced by <ROOT>/<BIN>/<VIZ>.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Xml;
using TWC.I2.Bulletin;
using TWC.I2.PlaylistManagement;
using TWC.I2.Util;
using TWC.I2.Util.DataAccess;
using TWC.I2.Util.Python;
using TWC.Util;
using TWC.Util.Logging;
using IConfig = TWC.I2.Util.Config;

public sealed class Worker : MarshalByRefObject, IWorker
{
    public override object InitializeLifetimeService() => null;

    string side, root, viz, bin;
    DateTime startTime;
    readonly List<KeyValuePair<string, Func<object>>> cases = new List<KeyValuePair<string, Func<object>>>();
    readonly Dictionary<string, Func<object>> byId = new Dictionary<string, Func<object>>();
    static readonly List<string> logLines = new List<string>();

    sealed class Capture : Log.IHandler
    {
        public Log.EntryType LogLevel { get; set; } = Log.EntryType.Debug;
        public bool UseForLogFailures { get; set; }
        public bool WillLogEntry(Log.EntryType level) => true;
        public void Write(XmlDocument doc)
        {
            string text = doc.DocumentElement.InnerText;
            // drop stack-trace lines ("   at ...", "--- End of ...") - they name build-specific frames
            text = string.Join("\n", text.Split('\n').Where(l => !l.TrimStart().StartsWith("at ") && !l.Contains("--- End of")).Select(l => l.TrimEnd('\r')).ToArray());
            lock (logLines) logLines.Add(doc.DocumentElement.Name + ": " + text);
        }
    }

    public string Init(string side, string root, string viz)
    {
        this.side = side;
        this.root = root;
        this.viz = viz;
        bin = AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\');
        var en = CultureInfo.GetCultureInfo("en-US");
        Thread.CurrentThread.CurrentCulture = en;
        Thread.CurrentThread.CurrentUICulture = en;

        Log.ClearHandlers();
        Log.DefaultHandler = new Capture();
        Log.SetLogLevel(Log.EntryType.Debug);
        Log.SetErrorProcessingMode(Log.ErrorProcessingMode.Continue);
        Log.SetTimeStampEntry(false);
        Log.SetProcessEntry(false);
        Log.SetThreadEntry(false);

        // everything below RootPath is the side's scratch copy of the unit's content (I2Content) + DAL snapshot
        IConfig.RootPath = root;
        IConfig.VizRoot = viz;
        IConfig.MapsRoot = Path.Combine(root, "Maps");
        IConfig.AltVolatileRoot = Path.Combine(root, "AltVolatile");
        IConfig.Platform = IConfig.HeadendProvisionEnum.I2JR;
        IConfig.HeadendProvisionType = IConfig.HeadendProvisionEnum.I2JR;
        TWC.SE.Util.BackChannelEvents.EventLogger.LogDir = Path.Combine(root, "Events");
        // ImageCutter.CutImages queues one cutter per image node on an SEThreadPool(MaxImageCuts); nodes
        // that share an output file race on File.Delete/File.Move (TWC.SE.GDIImageUtil) and the loser
        // logs "Cannot create a file when that file already exists" - a scheduling-dependent outcome in
        // the original as well. One cutter thread makes it deterministic; the cutting code is unchanged.
        IConfig.MaxImageCuts = 1;

        // EventDataRecord.SelectFromRotation starts a StartRandom="true" rotation at new Random().Next(..)
        // (time-seeded, so the two sides would pick different first events). Pre-seed those keys at 0
        // in its rotationIdMap: the rotation logic still runs, only the random start is fixed.
        var rotation = (Dictionary<string, int>)I2Type("TWC.I2.Util.DataAccess.DalStore.EventDataRecord")
            .GetField("rotationIdMap", BindingFlags.Static | BindingFlags.NonPublic).GetValue(null);
        foreach (var ev in Directory.GetFiles(Path.Combine(root, @"Managed\Events"), "*.xml").OrderBy(x => x, StringComparer.OrdinalIgnoreCase))
            if (Regex.IsMatch(File.ReadAllText(ev), "StartRandom\\s*=\\s*\"true\"", RegexOptions.IgnoreCase))
                rotation[Path.GetFileNameWithoutExtension(ev)] = 0;

        startTime = DateTime.Now;
        BuildCases();
        var asm = typeof(ProductConfig).Assembly;
        lock (logLines) logLines.Clear();
        return asm.Location + " sha256 " + Sha(asm.Location);
    }

    static string Sha(string path)
    {
        using (var sha = System.Security.Cryptography.SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(File.ReadAllBytes(path))).Replace("-", "").ToLowerInvariant();
    }

    static string ShaText(string text)
    {
        using (var sha = System.Security.Cryptography.SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(Encoding.UTF8.GetBytes(text))).Replace("-", "").ToLowerInvariant();
    }

    public string[] ListCases() => cases.Select(c => c.Key).ToArray();

    public string Run(string id)
    {
        lock (logLines) logLines.Clear();
        string res;
        try { res = Dump.Of(byId[id]()); }
        catch (Exception ex) { res = "EXCEPTION " + Dump.Exc(ex); }
        var sb = new StringBuilder(res);
        List<string> logs;
        lock (logLines) { logs = logLines.ToList(); logLines.Clear(); }
        logs.Sort(StringComparer.Ordinal);  // other threads (image cutting) may log in any order
        foreach (var l in logs) sb.Append("\n  log ").Append(l);
        return Normalize(sb.ToString());
    }

    string Normalize(string s)
    {
        foreach (var p in new[] { Tuple.Create(root, "<ROOT>"), Tuple.Create(bin, "<BIN>"), Tuple.Create(viz, "<VIZ>") })
        {
            s = Regex.Replace(s, Regex.Escape(p.Item1), p.Item2, RegexOptions.IgnoreCase);
            s = Regex.Replace(s, Regex.Escape(p.Item1.Replace('\\', '/')), p.Item2, RegexOptions.IgnoreCase);
        }
        // TWC.I2FSharpLib's ImageSequence.createVln names its .vln file with a random 6-character suffix
        s = Regex.Replace(s, "[A-Z0-9]{6}\\.vln", "~RANDOM~.vln");
        return s;
    }

    void Add(string id, Func<object> f)
    {
        cases.Add(new KeyValuePair<string, Func<object>>(id, f));
        byId[id] = f;
    }

    static Type I2Type(string name) => typeof(ProductConfig).Assembly.GetType(name, true);

    static object CallStatic(string type, string method, params object[] args)
    {
        try { return I2Type(type).GetMethod(method, BindingFlags.Static | BindingFlags.Public | BindingFlags.NonPublic).Invoke(null, args); }
        catch (TargetInvocationException e) { throw e.InnerException; }
    }

    // ------------------------------------------------------------------ cases
    void BuildCases()
    {
        string managed = Path.Combine(root, "Managed");
        MoonCases();
        CenterPointCases();
        TimeZoneCases();
        PlaylistParameterCases();
        GeoTableCases();
        BulletinCases(managed);
        DescriptorCases(managed);
        DalCases();
        PythonCases(managed);
        ProductConfigCases(managed);
        ProductCases(managed);
        PlaylistCases(managed);
        VocalCases(managed);
        ProcessorCases();
        JobFactoryCases();
        StoreCases();
        WrittenCases();
    }

    // MoonPhaseProcessor.CalcPhases over 1995-2040: a date every 31h07m (all hours/minutes over time),
    // findNext cycling 1..8; one case per year.
    void MoonCases()
    {
        for (int year = 1995; year <= 2040; year++)
        {
            int y = year;
            Add("moon/" + y, () =>
            {
                var sb = new StringBuilder();
                int i = 0;
                for (var d = new DateTime(y, 1, 1, 0, 0, 0).AddMinutes((y * 37) % 1440); d.Year == y; d = d.AddMinutes(31 * 60 + 7), i++)
                {
                    int n = 1 + i % 8;
                    sb.Append("\n").Append(d.ToString("s")).Append(" n=").Append(n).Append(" -> ");
                    try
                    {
                        var r = MoonPhaseProcessor.CalcPhases(d, n);
                        sb.Append(r == null ? "null" : string.Join("; ", r.Select(p => Dump.Scalar(p.Phase) + "@" + p.Date.ToString("s")).ToArray()));
                    }
                    catch (Exception ex) { sb.Append("EXCEPTION " + Dump.Exc(ex)); }
                }
                return sb.ToString();
            });
        }
    }

    // ImageCutter.ConvertCenterPoint (internal): the "W84.39-N33.75-<dist>" map centre keys of the product configs.
    void CenterPointCases()
    {
        string[] inputs = { "W84.39-N33.75-200", "W84.39-N33.75-75.5", "E10.5-S33.9-12", "W0-N0-0", "W180-S90-1000",
            "W84.39-N33.75", "W84.39", "", "W84,39-N33,75-200", "w84.39-n33.75-200", "W-84.39-N33.75-200", " W84.39 - N33.75 - 200 ",
            "W84.39-N33.75-200-5", "W1e2-N3.5e1-2e2", "W84.39-N33.75-NaN", null };
        foreach (var s in inputs)
        {
            var input = s;
            Add("centerpoint/" + (s ?? "<null>"), () => CallStatic("TWC.I2.PlaylistManagement.ImageCutter", "ConvertCenterPoint", input));
        }
    }

    // TimeZoneControl decoders (read-only: registry / TimeZoneInfo); never the Set* methods.
    void TimeZoneCases()
    {
        foreach (var tz in TimeZoneInfo.GetSystemTimeZones())
        {
            string id = tz.Id;
            Add("tz/" + id, () => new object[] {
                Try(() => TimeZoneControl.GetTimeZoneInformationFromString(id)),
                Try(() => TimeZoneControl.DecodeStandardTimeZoneStringAsTimeZoneInformation(id)),
                Try(() => TimeZoneControl.GetDynamicTimeZoneFromString(id)),
                Try(() => TimeZoneControl.DecodeStandardTimeZoneStringAsDynamicTimeZoneInfo(id)) });
        }
        string[] custom = { "300|-60|0:3:0:2:0:2:0:0|Eastern Daylight Time|0|0:11:0:1:0:2:0:0|Eastern Standard Time",
            "-60|||Dlt|||Std", "0|0|0:0:0:0:0:0:0:0|a|0|0:0:0:0:0:0:0:0|b", "300|-60|bad|x|0|0:11:0:1:0:2:0:0|y",
            "300|-60|0:3:0:2:0:2:0|x|0|0:11:0:1:0:2:0:0|y", "a|b|c|d|e|f|g", "1|2|3", "Not A Zone", "" };
        foreach (var c in custom)
        {
            string s = c;
            Add("tz/custom/" + s, () => new object[] {
                Try(() => TimeZoneControl.GetTimeZoneInformationFromString(s)),
                Try(() => TimeZoneControl.DecodeCustomTimeZoneStringAsTimeZoneInformation(s)),
                Try(() => TimeZoneControl.GetDynamicTimeZoneFromString(s)),
                Try(() => TimeZoneControl.DecodeCustomStringAsDynamicTimeZoneInfo(s)) });
        }
    }

    static object Try(Func<object> f)
    {
        try { return f(); } catch (Exception ex) { return "EXCEPTION " + Dump.Exc(ex); }
    }

    void PlaylistParameterCases()
    {
        var ps = new List<Func<PlaylistParameters>> {
            () => new PlaylistParameters("P1", @"domesticSD\A", 1800),
            () => new PlaylistParameters("P1_3", @"domesticSD\A;domesticSD\BulletinCrawl", 3600, 3, "logo1", "tag9", "8"),
            () => new PlaylistParameters("X", null, 0, 0, "  ", "", null),
            () => new PlaylistParameters(null, ";;a;;b;", -5),
        };
        string[] xml = {
            "<PlaylistParameters><PresentationId>id7</PresentationId><Flavor>domesticSD\\L</Flavor><Duration>2700</Duration><Iteration>2</Iteration><Logo>L</Logo><TagInstanceId>T</TagInstanceId><PreRoll>4</PreRoll><ReloadAndRepeat>true</ReloadAndRepeat></PlaylistParameters>",
            "<LoadPlaylist><PlaylistParameters><PresentationId>id8</PresentationId><Duration>x</Duration></PlaylistParameters></LoadPlaylist>",
            "<Other><Duration>12</Duration></Other>",
        };
        foreach (var x in xml)
        {
            string s = x;
            ps.Add(() => { var d = new XmlDocument(); d.LoadXml(s); return new PlaylistParameters(d.DocumentElement); });
        }
        for (int i = 0; i < ps.Count; i++)
        {
            var mk = ps[i];
            Add("playlistparams/" + i, () =>
            {
                var p = mk();
                var d = new XmlDocument();
                d.AppendChild(d.CreateElement("r"));
                var n1 = p.CreateNextIterationParameters();
                var n2 = n1.CreateNextIterationParameters();
                return new object[] { p.ToString(), p.FlavorList.ToList(), Try(() => p.AddXmlElement(d.DocumentElement)), Try(() => p.CreateLoadCommand()),
                    Try(() => p.CreateRunCommand(new DateTimeFrames(new DateTime(2016, 10, 6, 17, 21, 52), 12u))), n1.ToString(), n2.ToString(), p };
            });
        }
    }

    void GeoTableCases()
    {
        Add("geotable/ImageSequenceDefs", () => GeoSweep(new GeoImageTable<ImageSequenceDef>("ImageSequenceDefs.xml", "ImageSequenceDefs.xsd")));
        Add("geotable/CMRDefs", () => GeoSweep(new GeoImageTable<CMRDef>("CMRDefs.xml", "CMRDefs.xsd")));
    }

    static object GeoSweep<T>(GeoImageTable<T> t) where T : IGeoImageDef
    {
        var all = t.All;
        var sb = new StringBuilder(Dump.Of(all));
        var types = all.Select(d => (string)typeof(T).GetProperty("Type").GetValue(d, null)).Distinct().Concat(new[] { "Nope" }).ToList();
        var areas = all.Select(d => (string)typeof(T).GetProperty("Area").GetValue(d, null)).Distinct().Concat(new[] { "XX" }).ToList();
        foreach (var ty in types)
        {
            foreach (var ar in areas) sb.Append("\nFind(").Append(ty).Append(",").Append(ar).Append(") = ").Append(Dump.Of(Try(() => t.Find(ty, ar)), 2));
            for (float lon = -180; lon <= 180; lon += 7.5f)
                for (float lat = -60; lat <= 75; lat += 5f)
                {
                    var r = Try(() => t.Find(ty, lon, lat));
                    sb.Append("\nFind(").Append(ty).Append(",").Append(lon).Append(",").Append(lat).Append(") = ")
                      .Append(r == null ? "null" : r is string s ? s : (string)typeof(T).GetProperty("Area").GetValue(r, null));
                }
        }
        return sb.ToString();
    }

    void BulletinCases(string managed)
    {
        Add("bulletin/BulletinInfoTable", () =>
        {
            var t = new BulletinInfoTable();
            var sb = new StringBuilder(Dump.Of(t));
            var doc = new XmlDocument();
            doc.Load(Path.Combine(managed, @"Config\BulletinInfoCfg.xml"));
            var ph = new SortedSet<string>(); var sg = new SortedSet<string>(); var ac = new SortedSet<string>();
            foreach (XmlElement e in doc.SelectNodes("//BulletinInfo")) { ph.Add(e.GetAttribute("phenomena")); sg.Add(e.GetAttribute("significance")); ac.Add(e.GetAttribute("action")); }
            ac.Add("REM"); ac.Add("ZZZ"); ph.Add("QQ");
            foreach (var p in ph) foreach (var s in sg) foreach (var a in ac)
                        sb.Append("\n").Append(p + "." + s + "." + a).Append(" = ").Append(Dump.Of(Try(() => t.GetBulletinInfo(p, s, a)), 3));
            return sb.ToString();
        });
        Add("bulletin/HeadlineInfoTable", () =>
        {
            var t = new HeadlineInfoTable();
            var sb = new StringBuilder(Dump.Of(t));
            var doc = new XmlDocument();
            doc.Load(Path.Combine(managed, @"Config\HeadlineCfg.xml"));
            var ph = new SortedSet<string>(); var sg = new SortedSet<string>(); var ac = new SortedSet<string>(); var ty = new SortedSet<string>();
            foreach (XmlElement e in doc.SelectNodes("//HeadlineInfo")) { ph.Add(e.GetAttribute("phenomena")); sg.Add(e.GetAttribute("significance")); ac.Add(e.GetAttribute("action")); ty.Add(e.GetAttribute("type")); }
            ty.Add("Nope"); ty.Add(""); ph.Add("QQ");
            foreach (var p in ph) foreach (var s in sg) foreach (var a in ac) foreach (var y in ty)
                            sb.Append("\n").Append(p + "." + s + "." + a + "." + y).Append(" = ").Append(Dump.Of(Try(() => t.GetBulletinHeadlineInfo(p, s, a, y)), 3));
            return sb.ToString();
        });
    }

    void DescriptorCases(string managed)
    {
        foreach (var f in Directory.GetFiles(Path.Combine(managed, "DataRecordDescriptors"), "*.xml").OrderBy(x => x, StringComparer.OrdinalIgnoreCase))
        {
            string type = Path.GetFileNameWithoutExtension(f);
            Add("descriptor/record/" + type, () => new object[] { DataRecordDescriptor.Make(type), DataViewDescriptor.Make(type) });
        }
        foreach (var f in Directory.GetFiles(Path.Combine(managed, "DataViewDescriptors"), "*.xml").OrderBy(x => x, StringComparer.OrdinalIgnoreCase))
        {
            string type = Path.GetFileNameWithoutExtension(f);
            Add("descriptor/view/" + type, () => new object[] { DataViewDescriptor.Make(type), DataRecordDescriptor.Make(type), DataDescriptor.CreateFromDataType(type) });
        }
        Add("descriptor/none", () => new object[] { DataRecordDescriptor.Make("NoSuchType"), DataViewDescriptor.Make("NoSuchType"), DataDescriptor.CreateFromDataType("NoSuchType") });
    }

    // DataAccessLayer over the snapshot: key listing (all + wildcards) and Get of up to 24 evenly
    // spaced keys per record type, plus the static GetKey / GetExpiration on each record.
    void DalCases()
    {
        string dalDir = Path.Combine(root, @"Data\DAL");
        foreach (var f in Directory.GetFiles(dalDir).Where(x => Path.GetExtension(x) == "").OrderBy(x => x, StringComparer.OrdinalIgnoreCase))
        {
            string type = Path.GetFileName(f);
            Add("dal/" + type, () =>
            {
                var sb = new StringBuilder();
                using (var dal = new DataAccessLayer())
                {
                    var keys = dal.GetDataKeysList(type);
                    keys.Sort(StringComparer.Ordinal);
                    sb.Append("keys ").Append(keys.Count);
                    var desc = DataRecordDescriptor.Make(type);
                    int step = Math.Max(1, keys.Count / 24);
                    for (int i = 0; i < keys.Count; i += step)
                    {
                        string k = keys[i];
                        sb.Append("\n").Append(k).Append(" => ");
                        try
                        {
                            var doc = dal.Get(type, k);
                            sb.Append(doc == null ? "null" : doc.OuterXml);
                            if (doc != null && desc != null)
                            {
                                sb.Append("\n  GetKey ").Append(Dump.Of(Try(() => DataAccessLayer.GetKey(doc.DocumentElement, desc))));
                                sb.Append("\n  GetExpiration ").Append(Dump.Of(Try(() => DataAccessLayer.GetExpiration(doc.DocumentElement, desc))));
                            }
                        }
                        catch (Exception ex) { sb.Append("EXCEPTION " + Dump.Exc(ex)); }
                    }
                    if (keys.Count > 0)
                    {
                        string k0 = keys[0];
                        foreach (var w in new[] { k0.Substring(0, Math.Min(2, k0.Length)) + "*", "*" + k0.Substring(Math.Max(0, k0.Length - 2)), k0, "%", "zz*", "" })
                        {
                            var r = Try(() => { var l = dal.GetDataKeysList(type, w); l.Sort(StringComparer.Ordinal); return l.Count + " " + string.Join(",", l.Take(5).ToArray()); });
                            sb.Append("\nwildcard '").Append(w).Append("' => ").Append(Dump.Of(r));
                        }
                        var multi = Try(() => dal.Get(type, keys.Take(5).Concat(new[] { "no-such-key" }), false).OrderBy(e => e.Key, StringComparer.Ordinal).Select(e => e.Key + "=" + e.Value.OuterXml.Length).ToList());
                        sb.Append("\nmulti ").Append(Dump.Of(multi));
                    }
                    sb.Append("\nmissing ").Append(Dump.Of(Try(() => dal.Get(type, "no-such-key"))));
                }
                return sb.ToString();
            });
        }
        Add("dal/system+identity", () =>
        {
            using (var dal = new DataAccessLayer(new Dictionary<string, string> { { "logo", "L1" }, { "flavor", "F" }, { "tagInstanceId", "T" } }))
            {
                var sys = dal.Get("system", "system");
                // date/time fields of the system record are wall clock: keep only their shape
                return new object[] { Regex.Replace(sys.OuterXml, "\\d", "9"), dal.Get("identity", "identity"),
                    Try(() => dal.GetDataKeysList("system")), Try(() => dal.GetDataKeysList("identity")) };
            }
        });
        Add("dal/types", () => { using (var dal = new DataAccessLayer()) return new object[] { dal.GetDataRecordTypes().ToList(), dal.GetDataViewTypes().ToList(), dal.GetTypes().ToList() }; });
    }

    // PythonRunner as DalViewStore drives it (LoadData: param = Data(); param.x = """v""") on the
    // unit's DataViewDescriptors\Py scripts, every function with a sweep of parameter values.
    void PythonCases(string managed)
    {
        string py = Path.Combine(managed, @"DataViewDescriptors\Py");
        foreach (var f in Directory.GetFiles(py, "*.py").OrderBy(x => x, StringComparer.OrdinalIgnoreCase))
        {
            string file = f;
            string src = File.ReadAllText(file);
            var funcs = Regex.Matches(src, @"^def\s+(\w+)\s*\(\s*\)", RegexOptions.Multiline).Cast<Match>().Select(m => m.Groups[1].Value).ToList();
            var pars = Regex.Matches(src, @"param\.(\w+)").Cast<Match>().Select(m => m.Groups[1].Value).Distinct().OrderBy(x => x, StringComparer.Ordinal).ToList();
            foreach (var fn in funcs)
            {
                string func = fn;
                Add("python/" + Path.GetFileName(file) + "/" + func, () =>
                {
                    var sb = new StringBuilder();
                    foreach (var vals in ParamSets(pars))
                    {
                        sb.Append("\n").Append(string.Join(" ", vals.Select(kv => kv.Key + "=" + (kv.Value ?? "None")).ToArray())).Append(" -> ");
                        sb.Append(Dump.Of(Try(() => RunPy(file, vals, func))));
                    }
                    return sb.ToString();
                });
            }
        }
        Add("python/inline", () =>
        {
            var r = new PythonRunner();
            r.Execute("class Data:\n\tpass");
            var mod = r.CreateModule("", new Dictionary<string, object>(r.DefaultGlobals), false);
            r.Execute("x = 6*7\ns = 'a' + str(x)\ndef f(): return s * 2", mod);
            return new object[] { r.EvaluateAs<object>("f()", mod), r.EvaluateAs<object>("x / 4.0", mod), Try(() => r.EvaluateAs<object>("undefined_name", mod)), Try(() => { r.Execute("raise ValueError('boom')", mod); return "no"; }) };
        });
    }

    readonly Dictionary<string, object> runners = new Dictionary<string, object>();  // PythonRunner (object: keeps Worker loadable in the driver domain)

    object RunPy(string file, List<KeyValuePair<string, string>> vals, string func)
    {
        // DalViewStore.PyScriptRunnerLoader + LoadData + GetPyNodeValue, without the DAL
        PythonRunner runner;
        if (runners.TryGetValue(file, out var cached)) runner = (PythonRunner)cached;
        else
        {
            runner = new PythonRunner();
            if (File.Exists(file + ".include"))
            {
                var doc = new XmlDocument();
                doc.Load(file + ".include");
                foreach (XmlElement e in doc.SelectNodes("include/refs/ref")) runner.AddReference(e.InnerText);
                foreach (XmlElement e in doc.SelectNodes("include/imports/import")) runner.AddImportStatement(e.InnerText);
            }
            runner.FileName = file;
            runner.Execute("class Data:\n\tpass");
            runners[file] = runner;
        }
        var sb = new StringBuilder("param = Data()\n");
        foreach (var kv in vals) sb.AppendFormat("param.{0} = {1}\n", kv.Key, string.IsNullOrEmpty(kv.Value) ? "None" : "\"\"\"" + kv.Value + "\"\"\"");
        var mod = runner.CreateModule("", new Dictionary<string, object>(runner.DefaultGlobals), false);
        runner.Execute(sb.ToString(), mod);
        using (var dal = new DataAccessLayer())
        {
            mod.Globals.Add("dal", dal);
            mod = runner.RunScript(new PythonContext(), mod);
            object res = runner.EvaluateAs<object>(func + "()", mod);
            return res?.ToString();
        }
    }

    // parameter values typical of the DataView fields these scripts receive (per parameter name),
    // mixed with empty / unset / malformed ones; deterministic combinations (not the full product)
    static IEnumerable<List<KeyValuePair<string, string>>> ParamSets(List<string> pars)
    {
        string[] bad = { "N-O-T-S-E-T", "", null, "abc", "-1" };
        string[] fmts = { "%Y%m%d%H%M%S", "%m/%d/%Y", "%I:%M %p", "%A", "%a %b %d", "%H%M", "%Y%m%d", "%I:%M:%S %p", "%B %d, %Y", "%j" };
        Func<string, string[]> pool = n =>
        {
            string l = n.ToLowerInvariant();
            if (l.Contains("fmt") || l.Contains("format")) return fmts;
            if (l == "datepart") return new[] { "20161006", "20161231", "20160229", "20161006173000", "201610061730001234" };
            if (l == "timepart") return new[] { "173000", "000000", "235959", "070000" };
            if (l == "datetm") return new[] { "20161006173000", "20160101000000", "20161231235959" };
            if (l == "time") return new[] { "5:07 PM", "12:00 AM", "17:21:52", "5:07:09 PM", "11:59 PM" };
            if (l == "date") return new[] { "10/06/2016", "12/18/2026", "02/29/2016", "1/2/2003", "12/31/1999" };
            if (l == "epoch") return new[] { "1475774512", "0", "946684799", "2147483647" };
            if (l == "imagetype") return new[] { "radar.us", "Radar", "sat.us", "radsat.us" };
            if (l == "imagesize") return new[] { "720x480", "1280x720", "0x0" };
            if (l == "cutdir") return new[] { "cut1", "Radar/US", "" };
            return new[] { "1", "x", "20161006" };
        };
        for (int i = 0; i < 80; i++)
        {
            var l = new List<KeyValuePair<string, string>>();
            for (int j = 0; j < pars.Count; j++)
            {
                var p = pool(pars[j]);
                // mostly in-range values; every 5th draw for a parameter is a bad one
                string v = (i + j) % 5 == 4 ? bad[(i / 5 + j) % bad.Length] : p[(i * (j + 1) + i / p.Length + j) % p.Length];
                l.Add(new KeyValuePair<string, string>(pars[j], v));
            }
            yield return l;
            if (pars.Count == 0) yield break;
        }
    }

    static List<string> ProductGroups(string managed)
    {
        string prodRoot = Path.Combine(managed, "Products");
        return Directory.GetDirectories(prodRoot, "*", SearchOption.AllDirectories)
            .Where(d => Directory.GetFiles(d, "*.xml").Any(x => !x.EndsWith("Cfg.xml", StringComparison.OrdinalIgnoreCase)))
            .Select(d => d.Substring(prodRoot.Length + 1)).OrderBy(x => x, StringComparer.OrdinalIgnoreCase).ToList();
    }

    void ProductConfigCases(string managed)
    {
        string prodRoot = Path.Combine(managed, "Products");
        foreach (var g in ProductGroups(managed))
        {
            foreach (var f in Directory.GetFiles(Path.Combine(prodRoot, g), "*.xml").Where(x => !x.EndsWith("Cfg.xml", StringComparison.OrdinalIgnoreCase)).OrderBy(x => x, StringComparer.OrdinalIgnoreCase))
            {
                string dir = Path.GetDirectoryName(f), name = Path.GetFileNameWithoutExtension(f);
                Add("productconfig/" + g + "/" + name, () => LoadConfigDump(new[] { Path.Combine(dir, name + "_DfltCfg.xml"), Path.Combine(dir, name + "_Cfg.xml") }));
            }
        }
        foreach (var f in Directory.GetFiles(Path.Combine(managed, "Flavors"), "*_Cfg.xml", SearchOption.AllDirectories).OrderBy(x => x, StringComparer.OrdinalIgnoreCase))
        {
            string file = f;
            Add("flavorconfig/" + file.Substring(managed.Length + 1), () => LoadConfigDump(new[] { file }));
        }
        Add("productconfig/none", () => LoadConfigDump(new string[0]));
    }

    object LoadConfigDump(string[] files)
    {
        using (var dal = new DataAccessLayer())
        {
            ProductConfig.ResetMachineConfig();
            var cfg = ProductConfig.LoadConfig(files, DataViewTimes.BuildDataViewTimes(), dal);
            var dict = (Dictionary<string, string>)typeof(ProductConfig).GetField("configDictionary", BindingFlags.Instance | BindingFlags.NonPublic).GetValue(cfg);
            var resolved = dict.Keys.OrderBy(k => k, StringComparer.Ordinal).Select(k => k + " -> " + Dump.Of(Try(() => cfg.FindKey(k)))).ToList();
            var tricky = new[] { "{LocKey}", "{{PrimaryLocation}}", "x{PrimaryLocation}y{CityName}", "{NoSuch}", "{", "}", "", "{PrimaryLocation", "DayPlusOne", "{DayPlusOne}" }
                .Select(k => k + " -> " + Dump.Of(Try(() => cfg.FindKey(k)))).ToList();
            var records = cfg.RecordDictionary.OrderBy(e => e.Key, StringComparer.Ordinal).Select(e => e.Key + " -> " + e.Value.OuterXml).ToList();
            var fields = Dump.Fields(typeof(ProductConfig))
                .Where(fi => fi.Name != "dataViewTimesDictionary")  // wall-clock derived; its use shows in FindKey above
                .Select(fi => fi.Name + "=" + Dump.Of(fi.GetValue(cfg), 6)).ToList();
            return new object[] { cfg.ID, resolved, tricky, records, fields };
        }
    }

    // DynamicPlaylistEngine.GetAvailableProducts per product group (product definitions, rules,
    // config, data loading through DataViews/Python/XSL, scene refs), BuildAirCheckPlaylist per product.
    void ProductCases(string managed)
    {
        string prodRoot = Path.Combine(managed, "Products");
        foreach (var g in ProductGroups(managed))
        {
            string group = g;
            Add("products/" + group, () =>
            {
                using (var dal = new DataAccessLayer())
                {
                    ProductConfig.ResetMachineConfig();
                    var dpe = new DynamicPlaylistEngine(new GeoImageTable<ImageSequenceDef>("ImageSequenceDefs.xml", "ImageSequenceDefs.xsd"), new GeoImageTable<CMRDef>("CMRDefs.xml", "CMRDefs.xsd"));
                    var prods = dpe.GetAvailableProducts(new[] { group }, new[] { "Bucket1", "Forecast" }, new[] { "Icon1" }, dal);
                    var xml = Try(() => dpe.ConvertPlaylistToXml(prods));
                    return new object[] { prods.Select(DumpProduct).ToList(), xml };
                }
            });
        }
        foreach (var g in ProductGroups(managed))
        {
            foreach (var f in Directory.GetFiles(Path.Combine(prodRoot, g), "*.xml").Where(x => !x.EndsWith("Cfg.xml", StringComparison.OrdinalIgnoreCase)).OrderBy(x => x, StringComparer.OrdinalIgnoreCase))
            {
                string group = g, name = Path.GetFileNameWithoutExtension(f);
                Add("aircheck/" + group + "/" + name, () =>
                {
                    using (var dal = new DataAccessLayer())
                    {
                        ProductConfig.ResetMachineConfig();
                        var dpe = new DynamicPlaylistEngine(new GeoImageTable<ImageSequenceDef>("ImageSequenceDefs.xml", "ImageSequenceDefs.xsd"), new GeoImageTable<CMRDef>("CMRDefs.xml", "CMRDefs.xsd"));
                        var pl = dpe.BuildAirCheckPlaylist(group, name, dal);
                        return pl.Products.Select(DumpProduct).ToList();
                    }
                });
            }
        }
    }

    // every field of the Product (config, rules result, scene data refs with their data documents);
    // the system record's clock fields (date/time/hour/...) are masked
    static object DumpProduct(Product p)
    {
        foreach (var r in p.SceneDataRefs)
            if (r.DataType != null && r.ResolvedKey != null)
            {
                if (!seenKeys.TryGetValue(r.DataType, out var set)) seenKeys[r.DataType] = set = new SortedSet<string>(StringComparer.Ordinal);
                set.Add(r.ResolvedKey);
            }
        return MaskClock(Dump.Of(p, 7));
    }

    // resolved keys of the scene data refs seen in the product cases, per data type (used by vocal/*)
    static readonly Dictionary<string, SortedSet<string>> seenKeys = new Dictionary<string, SortedSet<string>>();

    static string MaskClock(string s) => Regex.Replace(s, "<(date|time|dateUTC|timeUTC|hour|minute|second)>[^<]*<", "<$1>~<");

    // PlaylistBuilder.GeneratePlaylist per flavor of the unit (flavor rules -> theme -> windows -> DPE).
    void PlaylistCases(string managed)
    {
        string flv = Path.Combine(managed, "Flavors");
        var flavors = Directory.GetFiles(flv, "*.xml", SearchOption.AllDirectories).Where(x => !x.EndsWith("_Cfg.xml", StringComparison.OrdinalIgnoreCase))
            .Select(x => x.Substring(flv.Length + 1, x.Length - flv.Length - 5)).OrderBy(x => x, StringComparer.OrdinalIgnoreCase).ToList();
        var extra = new[] { Tuple.Create(@"domesticSD\A;domesticSD\BulletinCrawl", 1800, (string)null), Tuple.Create(@"nosuch\flavor", 1800, (string)null), Tuple.Create("", 1800, (string)null), Tuple.Create(@"domesticSD\L", 1800, @"domesticSD\BulletinCrawl") };
        int[] durations = { 1800, 3600, 900 };
        foreach (var f in flavors)
            foreach (var d in durations)
                AddPlaylist(f, d, null);
        foreach (var e in extra) AddPlaylist(e.Item1, e.Item2, e.Item3);
        // every theme directly: PlaylistBuilder uses the "flavor" as theme name when no flavor file has
        // that name (DeriveTheme), so this runs each theme's windows / product groups through the DPE
        string thm = Path.Combine(managed, "Themes");
        foreach (var t in Directory.GetFiles(thm, "*.xml", SearchOption.AllDirectories).OrderBy(x => x, StringComparer.OrdinalIgnoreCase))
            foreach (var d in new[] { 900, 1800, 2700, 3600 })
                AddPlaylist(t.Substring(thm.Length + 1, t.Length - thm.Length - 5), d, null, "theme/");
    }

    // the job context the DataPump's playlist job passes (DeriveTheme stores LoadInfo for movie
    // decisions in its queue properties); one queue for the whole run, its LoadProps cleared per case
    TWC.Util.JobProcessor.JobContext jobContext;

    void AddPlaylist(string flavor, int duration, string logo, string prefix = "playlist/")
    {
        Add(prefix + flavor + "/" + duration + (logo != null ? "/logo=" + logo : ""), () =>
        {
            if (jobContext == null)
            {
                jobContext = new TWC.Util.JobProcessor.JobContext();
                jobContext.SetQueue(new TWC.Util.JobProcessor.JobQueue("Playlist"));
            }
            jobContext.QueueProperties.Remove(LoadInfo.LOAD_PROPS);
            using (var dal = new DataAccessLayer())
            {
                ProductConfig.ResetMachineConfig();
                var pp = new PlaylistParameters("PRES_" + duration, flavor, duration, 0, logo);
                var b = new PlaylistBuilder(dal, jobContext, pp);
                var doc = b.GeneratePlaylist();
                string x = doc == null ? "null" : MaskClock(doc.OuterXml);
                jobContext.QueueProperties.TryGetValue(LoadInfo.LOAD_PROPS, out var lp);
                var loads = (lp as List<LoadInfo>)?.Select(l => l.PresentationId + " " + l.Duration + " valid=" + l.Valid).ToList();
                return new object[] { x, b.CopySplitWasGenerated, b.CleanupPlaylist, pp.ToString(), loads };
            }
        });
    }

    // VocalClipManager.GetAndBuildAudio for every VocalSequence data cut over keys of its source record.
    void VocalCases(string managed)
    {
        foreach (var f in Directory.GetFiles(Path.Combine(managed, @"DataCuts\VocalSequence"), "*.xml").OrderBy(x => x, StringComparer.OrdinalIgnoreCase))
        {
            string recType = Path.GetFileNameWithoutExtension(f);
            var doc = new XmlDocument();
            doc.Load(f);
            string src = doc.SelectSingleNode("/VocalSequence/srcRec")?.InnerText;
            Add("vocal/" + recType, () =>
            {
                var sb = new StringBuilder("src " + src);
                using (var dal = new DataAccessLayer())
                {
                    var keys = seenKeys.TryGetValue(recType, out var set) ? set.ToList() : new List<string>();
                    foreach (var k in keys.Concat(new[] { "no-such-key" }))
                    {
                        var r = Try(() => new VocalClipManager().GetAndBuildAudio(recType, k, dal));
                        sb.Append("\n").Append(k).Append(" => ").Append(Dump.Of(r));
                    }
                }
                var clips = Path.Combine(IConfig.VolatileRoot, "VocalClips");
                if (Directory.Exists(clips))
                    foreach (var c in Directory.GetFiles(clips, "*", SearchOption.AllDirectories).OrderBy(x => x, StringComparer.OrdinalIgnoreCase))
                        sb.Append("\nfile ").Append(c).Append(" ").Append(new FileInfo(c).Length).Append(" ").Append(Sha(c));
                return sb.ToString();
            });
        }
    }

    // Data processors that the ingest path calls: airport delays (AirportDelayIndexes), hurricane
    // tracker (DerivedHTRecord), traffic incident prioritisation; inputs from the snapshot.
    void ProcessorCases()
    {
        Add("processor/AirportDelay", () =>
        {
            var sb = new StringBuilder();
            List<XmlDocument> recs;
            using (var dal = new DataAccessLayer())
            {
                var keys = dal.GetDataKeysList("AirportDelays");
                keys.Sort(StringComparer.Ordinal);
                recs = keys.Select(k => dal.Get("AirportDelays", k)).Where(d => d != null).ToList();
            }
            foreach (var r in recs.Take(40))
            {
                var data = new XmlDocument();
                data.AppendChild(data.CreateElement("Data"));
                data.DocumentElement.AppendChild(data.ImportNode(r.DocumentElement, true));
                sb.Append("\n").Append(Dump.Of(Try(() => { AirportDelayProcessorCall(data); return "ok"; })));
                using (var dal = new DataAccessLayer())
                {
                    var ik = dal.GetDataKeysList("AirportDelayIndexes");
                    ik.Sort(StringComparer.Ordinal);
                    foreach (var k in ik) sb.Append("\n  ").Append(k).Append(" = ").Append(dal.Get("AirportDelayIndexes", k, false, false)?.OuterXml ?? "null");
                }
            }
            return sb.ToString();
        });
        Add("processor/HurricaneTracker", () =>
        {
            var sb = new StringBuilder();
            string[] storms = { "HURRICANE ALPHA", "TROPICAL STORM BETA", "Tropical Depression Gamma", "POST-TROPICAL DELTA", "HURRICANE ALPHA" };
            string[] ids = { "AL012016", "AL022016", "EP032016", "AL042016", "AL012016" };
            for (int i = 0; i < storms.Length; i++)
            {
                var data = new XmlDocument();
                data.LoadXml($"<Data><DerivedHTRecord><HTHdr><HTStrmId HTStrmNm=\"{storms[i]}\">{ids[i]}</HTStrmId><procTm>2016100{i}120000</procTm></HTHdr><HTData><lat>2{i}.5</lat><long>-7{i}.25</long></HTData></DerivedHTRecord></Data>");
                HurricaneTrackerProcessor.ProcessHTRecord(data);
                using (var dal = new DataAccessLayer())
                {
                    var ik = dal.GetDataKeysList("DerivedHTRecord");
                    ik.Sort(StringComparer.Ordinal);
                    sb.Append("\nafter ").Append(ids[i]).Append(": ");
                    foreach (var k in ik) sb.Append("\n  ").Append(k).Append(" = ").Append(dal.Get("DerivedHTRecord", k, false, false)?.OuterXml ?? "null");
                }
            }
            return sb.ToString();
        });
        Add("processor/TrafficIncident", () =>
        {
            var sb = new StringBuilder();
            var cfg = Try(() => new TWC.I2.TrafficIncident.TrafficIncidentConfig());
            sb.Append("config ").Append(Dump.Of(cfg, 4));
            // incidents around the unit's primary location (W84.39 N33.75), deterministic spread
            var rnd = new Random(1234);
            string[] sev = { "1", "2", "3", "4" }; string[] types = { "Accident", "Construction", "Congestion", "Event", "Weather" };
            for (int round = 0; round < 6; round++)
            {
                var doc = new XmlDocument();
                var rootEl = doc.CreateElement("Data");
                doc.AppendChild(rootEl);
                int n = 3 + round * 7;
                for (int i = 0; i < n; i++)
                {
                    double lat = 33.75 + (rnd.NextDouble() - 0.5) * (0.2 + round * 0.4), lon = -84.39 + (rnd.NextDouble() - 0.5) * (0.2 + round * 0.4);
                    var e = doc.CreateElement("DerivedTNRecord");
                    e.InnerXml = $"<TNHdr><incidentId>I{round}_{i}</incidentId></TNHdr><TNData><lat>{lat.ToString("R", CultureInfo.InvariantCulture)}</lat><long>{lon.ToString("R", CultureInfo.InvariantCulture)}</long>" +
                                 $"<severity>{sev[rnd.Next(sev.Length)]}</severity><type>{types[rnd.Next(types.Length)]}</type><roadClosed>{(rnd.Next(4) == 0 ? "true" : "false")}</roadClosed><startTime>2016100{round}1{i % 10}0000</startTime></TNData>";
                    rootEl.AppendChild(e);
                }
                sb.Append("\nround ").Append(round).Append(" => ").Append(Dump.Of(Try(() => TWC.I2.TrafficIncident.TrafficIncidentProcessor.GetPrioritizedIncidents(doc))));
            }
            return sb.ToString();
        });
    }

    // JobFactoryReflection / JobTypeFactoryReflection / JobFuncFactoryReflection over the unit's job
    // assembly (the UNIT's TWC.I2FSharpLib.dll for both sides, so only TWC.I2Libs differs).
    void JobFactoryCases()
    {
        string fsLib = Path.Combine(Environment.GetEnvironmentVariable("I2LIBSCOMPARE_UNIT_I2") ?? @"I:\Program Files (x86)\TWC\i2", "TWC.I2FSharpLib.dll");
        if (!File.Exists(fsLib)) return;
        var list = new List<string> { fsLib, Path.Combine(bin, "TWC.I2Libs.dll") };
        foreach (TWC.I2.JobFactory.JobSecurityLevel lvl in Enum.GetValues(typeof(TWC.I2.JobFactory.JobSecurityLevel)))
            foreach (var filter in new[] { null, "", "Playlist", "^Get", "data|log", "[" })
            {
                var l = lvl; var f = filter;
                Add("jobfactory/document/" + l + "/" + (f ?? "<null>"), () => TWC.I2.JobFactory.JobFactoryReflection.Document(list, f, l));
            }
        Add("jobfactory/make", () =>
        {
            var doc = TWC.I2.JobFactory.JobFactoryReflection.Document(list);
            var requests = doc.SelectNodes("//*[local-name()='workRequest' or local-name()='WorkRequest' or local-name()='request']").Cast<XmlNode>().Select(n => n.InnerText)
                .Concat(Regex.Matches(doc.OuterXml, "name=\"([^\"]+)\"").Cast<Match>().Select(m => m.Groups[1].Value))
                .Concat(new[] { "NoSuchJob", "" }).Distinct().OrderBy(x => x, StringComparer.Ordinal).ToList();
            var tf = new TWC.I2.JobFactory.JobTypeFactoryReflection(list);
            var ff = new TWC.I2.JobFactory.JobFuncFactoryReflection(list);
            var sb = new StringBuilder();
            foreach (var r in requests)
                sb.Append("\n").Append(r).Append(" type=").Append(Dump.Of(Try(() => tf.Make(r).ToList()), 4)).Append(" func=").Append(Dump.Of(Try(() => ff.Make(r).ToList()), 4));
            return sb.ToString();
        });
    }

    // What the run left behind under the side's root (after every other case): DAL stores written
    // since Init (all rows; clock-derived ExpirationDate digits masked) and other written files
    // (size + sha256; random 6-character name parts masked). Volatile\ImageCut is left out: it holds
    // the temp files of parallel image cuts that lost a File.Delete/Move race on the same output
    // (TWC.SE.GDIImageUtil), whose number varies from run to run.
    readonly Dictionary<string, HashSet<string>> keysAtStart = new Dictionary<string, HashSet<string>>();

    void WrittenCases()
    {
        using (var dal = new DataAccessLayer())
            foreach (var f in Directory.GetFiles(Path.Combine(root, @"Data\DAL")).Where(x => Path.GetExtension(x) == ""))
                keysAtStart[Path.GetFileName(f)] = new HashSet<string>(dal.GetDataKeysList(Path.GetFileName(f)), StringComparer.Ordinal);
        Add("written/dal", () =>
        {
            var sb = new StringBuilder();
            string dalDir = Path.Combine(root, @"Data\DAL");
            foreach (var f in Directory.GetFiles(dalDir).Where(x => Path.GetExtension(x) == "" && File.GetLastWriteTime(x) > startTime).OrderBy(x => x, StringComparer.OrdinalIgnoreCase))
            {
                string type = Path.GetFileName(f);
                using (var dal = new DataAccessLayer())
                {
                    var keys = dal.GetDataKeysList(type);
                    keys.Sort(StringComparer.Ordinal);
                    sb.Append("\n").Append(type).Append(" ").Append(keys.Count);
                    if (keysAtStart.TryGetValue(type, out var before) && before.Count > 3000)
                    {
                        // large snapshot store: the keys added or removed since Init, with the added rows
                        var now = new HashSet<string>(keys, StringComparer.Ordinal);
                        var removed = before.Where(k => !now.Contains(k)).OrderBy(k => k, StringComparer.Ordinal).ToList();
                        sb.Append(" (large; ").Append(removed.Count).Append(" removed: ").Append(string.Join(",", removed.Take(50).ToArray())).Append(")");
                        keys = keys.Where(k => !before.Contains(k)).ToList();
                    }
                    foreach (var k in keys)
                    {
                        sb.Append("\n  ").Append(k).Append(" = ").Append(Regex.Replace(dal.Get(type, k, false, false)?.OuterXml ?? "null", "<(ExpirationDate|procTm)>\\d+<", "<$1>~<"));
                    }
                }
            }
            return sb.ToString();
        });
        Add("written/files", () =>
        {
            var sb = new StringBuilder();
            // .vln files embed the absolute root path (BASE_PATH '...'): compared with the path normalized
            foreach (var f in Directory.GetFiles(root, "*", SearchOption.AllDirectories)
                .Where(x => File.GetLastWriteTime(x) > startTime && !x.StartsWith(Path.Combine(root, @"Data\DAL"), StringComparison.OrdinalIgnoreCase)
                            && !x.StartsWith(Path.Combine(root, @"Volatile\ImageCut\"), StringComparison.OrdinalIgnoreCase))
                .Select(x => new
                {
                    rel = Regex.Replace(x.Substring(root.Length + 1), "[A-Z0-9]{6}(?=\\.\\w+$)", "~RANDOM~"),
                    content = Path.GetExtension(x) == ".vln" ? "vln(normalized) " + ShaText(Normalize(File.ReadAllText(x))) : new FileInfo(x).Length + " " + Sha(x)
                })
                .OrderBy(x => x.rel, StringComparer.OrdinalIgnoreCase).ThenBy(x => x.content, StringComparer.Ordinal))
                sb.Append("\n").Append(f.rel).Append(" ").Append(f.content);
            return sb.ToString();
        });
    }

    static void AirportDelayProcessorCall(XmlDocument d) => TWC.I2.AirportDelay.AirportDelayProcessor.ProcessAirportDelayRecord(d);

    // DataAccessLayer writes (last: they change the side's DAL): Store/StoreData, Delete, Truncate,
    // Clean on record types with an expiration rule and without.
    void StoreCases()
    {
        foreach (var t in new[] { "TidesForecast", "AirportDelays", "Mapping", "PLRecord", "TropicalAdvisory", "SKRecord" })
        {
            string type = t;
            Add("store/" + type, () =>
            {
                var sb = new StringBuilder();
                using (var dal = new DataAccessLayer())
                {
                    var keys = dal.GetDataKeysList(type);
                    keys.Sort(StringComparer.Ordinal);
                    var recs = keys.Take(6).Select(k => dal.Get(type, k)).Where(d => d != null).ToList();
                    sb.Append("before ").Append(keys.Count);
                    var data = new XmlDocument();
                    data.AppendChild(data.CreateElement("Data"));
                    foreach (var r in recs) data.DocumentElement.AppendChild(data.ImportNode(r.DocumentElement, true));
                    sb.Append("\nDelete(first) ").Append(Dump.Of(Try(() => { dal.Delete(type, keys[0]); return "ok"; })));
                    sb.Append("\nStoreData ").Append(Dump.Of(Try(() => { dal.StoreData(data); return "ok"; })));
                    sb.Append("\nStore(single) ").Append(Dump.Of(Try(() => { var one = new XmlDocument(); one.AppendChild(one.ImportNode(recs[0].DocumentElement, true)); dal.Store(one); return "ok"; })));
                    dal.ForceClear();
                    foreach (var k in keys.Take(8)) sb.Append("\n  ").Append(k).Append(" = ").Append(Dump.Of(Try(() => dal.Get(type, k, false, false)?.OuterXml)));
                    sb.Append("\nDeleteKeys ").Append(Dump.Of(Try(() => { dal.Delete(type, keys.Skip(1).Take(2)); return "ok"; })));
                    sb.Append("\nClean ").Append(Dump.Of(Try(() => { dal.Clean(type); return "ok"; })));
                    var after = dal.GetDataKeysList(type);
                    after.Sort(StringComparer.Ordinal);
                    sb.Append("\nafter ").Append(after.Count).Append(" ").Append(string.Join(",", after.Take(10).ToArray()));
                    sb.Append("\nTruncate ").Append(Dump.Of(Try(() => { dal.TruncateRecord(type); return dal.GetDataKeysList(type).Count; })));
                    sb.Append("\nread-only view Store ").Append(Dump.Of(Try(() => { var v = new XmlDocument(); v.LoadXml("<LocalObs><x/></LocalObs>"); dal.Store(v); return "ok"; })));
                    sb.Append("\nread-only system Store ").Append(Dump.Of(Try(() => { var v = new XmlDocument(); v.LoadXml("<system><x/></system>"); dal.Store(v); return "ok"; })));
                }
                return sb.ToString();
            });
        }
    }
}
