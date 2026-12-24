// RulesetCompare: behavioral comparison of the original and the rebuilt TWC.I2FSharpBaseLib.
//
//   RulesetCompare.exe compare [--orig <dll>] [--rebuilt <dll>] [--root <dir>] [--scenarios <n>] [--work <dir>]
//       copies this program next to each of the two TWC.I2FSharpBaseLib.dll into <work>\orig and
//       <work>\rebuilt, runs "eval" in both, compares the two result files line by line and
//       exits 0 when they are identical.
//   RulesetCompare.exe eval <root> <out.txt> [scenarios]
//       evaluates with whatever TWC.I2FSharpBaseLib.dll sits next to the program.
//
// What "eval" records, for every XML file under <root> that contains a <Ruleset> (product, flavor,
// theme and default-config rules of the unit, E:\Program Files (x86)\TWC\i2\Managed):
//   * parse:    every rule of XmlParser.loadRulesetFromXml, printed with RuleEval.pprintExpr,
//               or the parse exception;
//   * per scenario (deterministic pseudo-random data documents for every data source / field the
//     file's rules reference, values drawn around the literals of the file, with missing fields,
//     unparsable text and missing documents mixed in; scenario 0 is "no data at all"):
//       - RuleEval.evalRule of every rule in a fresh Context (true / false / exception text),
//       - IRuleset.Evaluate of XmlParser.parseRulesetXmlDoc (the selected result or exception text),
//       - the values the evaluation cached in the Context (pprintValue of each).
// The data documents are built the way the DataAccessLayer delivers them to the rules: a document
// whose document element holds the field as a dotted path (a.b -> <a><b>text</b></a>).
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;
using System.Xml;
using Microsoft.FSharp.Core;
using Microsoft.FSharp.Collections;
using TWC.I2.Common;
using TWC.I2.Rulesets;

static class Program
{
    const string DefaultRoot = @"I:\Program Files (x86)\TWC\i2\Managed";
    const string DefaultOrig = @"I:\Program Files (x86)\TWC\i2\TWC.I2FSharpBaseLib.dll";

    static int Main(string[] args)
    {
        CultureInfo.DefaultThreadCurrentCulture = CultureInfo.GetCultureInfo("en-US");
        System.Threading.Thread.CurrentThread.CurrentCulture = CultureInfo.GetCultureInfo("en-US");
        if (args.Length >= 3 && args[0] == "eval")
            return Eval(args[1], args[2], args.Length > 3 ? int.Parse(args[3]) : 24);
        if (args.Length >= 1 && args[0] == "compare")
            return Compare(args);
        Console.Error.WriteLine("usage: RulesetCompare compare [--orig dll] [--rebuilt dll] [--root dir] [--scenarios n] [--work dir]");
        Console.Error.WriteLine("       RulesetCompare eval <root> <out.txt> [scenarios]");
        return 2;
    }

    static string Opt(string[] args, string name, string def)
    {
        int i = Array.IndexOf(args, name);
        return i >= 0 && i + 1 < args.Length ? args[i + 1] : def;
    }

    // ---------------------------------------------------------------- compare
    static int Compare(string[] args)
    {
        string self = typeof(Program).Assembly.Location;
        string here = Path.GetDirectoryName(self);
        string orig = Opt(args, "--orig", DefaultOrig);
        string rebuilt = Opt(args, "--rebuilt", Path.GetFullPath(Path.Combine(here, @"..\..\..\..\..\src\TWC.I2FSharpBaseLib\bin\Release\net40\TWC.I2FSharpBaseLib.dll")));
        string root = Opt(args, "--root", DefaultRoot);
        string scenarios = Opt(args, "--scenarios", "24");
        string work = Opt(args, "--work", @"G:\OS2-stage\TWC.I2FSharpBaseLib-tests");
        var outs = new List<string>();
        foreach (var side in new[] { ("orig", orig), ("rebuilt", rebuilt) })
        {
            string dir = Path.Combine(work, side.Item1);
            Directory.CreateDirectory(dir);
            foreach (var f in Directory.GetFiles(here))
                File.Copy(f, Path.Combine(dir, Path.GetFileName(f)), true);
            File.Copy(side.Item2, Path.Combine(dir, "TWC.I2FSharpBaseLib.dll"), true);
            string pdb = Path.Combine(dir, "TWC.I2FSharpBaseLib.pdb");
            if (File.Exists(pdb)) File.Delete(pdb);
            string outFile = Path.Combine(work, side.Item1 + ".txt");
            var psi = new ProcessStartInfo(Path.Combine(dir, Path.GetFileName(self)), $"eval \"{root}\" \"{outFile}\" {scenarios}")
            { UseShellExecute = false, WorkingDirectory = dir };
            using (var p = Process.Start(psi)) { p.WaitForExit(); if (p.ExitCode != 0) { Console.Error.WriteLine($"{side.Item1}: eval failed ({p.ExitCode})"); return 2; } }
            outs.Add(outFile);
        }
        // "#!" lines name the implementation that ran; they differ by design
        foreach (var o in outs) Console.WriteLine(File.ReadLines(o).First());
        var a = File.ReadAllLines(outs[0]).Where(l => !l.StartsWith("#!")).ToArray();
        var b = File.ReadAllLines(outs[1]).Where(l => !l.StartsWith("#!")).ToArray();
        int diffs = 0;
        for (int i = 0; i < Math.Max(a.Length, b.Length); i++)
        {
            string x = i < a.Length ? a[i] : "<eof>", y = i < b.Length ? b[i] : "<eof>";
            if (x != y && diffs++ < 20) { Console.WriteLine("- " + x); Console.WriteLine("+ " + y); }
        }
        var stats = a.Where(l => l.StartsWith("# ")).ToList();
        foreach (var s in stats) Console.WriteLine(s);
        Console.WriteLine($"compared {a.Length} result lines (orig) with {b.Length} (rebuilt): {diffs} differences");
        return diffs == 0 ? 0 : 1;
    }

    // ---------------------------------------------------------------- eval
    static int Eval(string root, string outFile, int scenarios)
    {
        var files = Directory.GetFiles(root, "*.xml", SearchOption.AllDirectories)
            .Where(f => File.ReadAllText(f).Contains("<Ruleset"))
            .OrderBy(f => f, StringComparer.OrdinalIgnoreCase).ToList();
        int nRules = 0, nEval = 0, nTrue = 0, nFalse = 0, nExc = 0, nParseErr = 0;
        using (var w = new StreamWriter(outFile, false, new UTF8Encoding(false)))
        {
            string impl = typeof(RuleEval).Assembly.Location;
            using (var sha = System.Security.Cryptography.SHA256.Create())
                w.WriteLine("#! implementation: " + impl + " sha256 " + BitConverter.ToString(sha.ComputeHash(File.ReadAllBytes(impl))).Replace("-", "").ToLowerInvariant());
            foreach (var file in files)
            {
                string rel = file.Substring(root.Length).TrimStart('\\');
                var doc = new XmlDocument();
                doc.Load(file);
                string resultName = ResultName(doc);
                FSharpList<RuleEval.Rule<string>> rules;
                try
                {
                    rules = XmlParser.loadRulesetFromXml(RulesetDef.symtab, doc, resultName,
                        FSharpFunc<XmlElement, string>.FromConverter(e => e == null ? "<null>" : e.OuterXml));
                }
                catch (Exception ex) { w.WriteLine($"P|{rel}|parse error|{Exc(ex)}"); nParseErr++; continue; }
                var ruleList = rules.ToList();
                nRules += ruleList.Count;
                for (int i = 0; i < ruleList.Count; i++)
                    w.WriteLine($"P|{rel}|{i}|{RuleEval.pprintExpr(ruleList[i].expr)}");

                var fields = Fields(doc);
                var lits = Literals(doc);
                using (IRuleset<string> rs = XmlParser.parseRulesetXmlDoc(doc, resultName, n => n == null ? "<null>" : n.OuterXml))
                {
                    for (int s = 0; s < scenarios; s++)
                    {
                        var data = s == 0 ? null : MakeData(doc, fields, lits, Seed(rel, s));
                        for (int i = 0; i < ruleList.Count; i++)
                        {
                            var ctx = new RuleEval.Context(RulesetDef.symtab,
                                (IDictionary<string, XmlDocument>)data ?? RulesetDef.emptyData,
                                new Dictionary<string, FSharpOption<RuleEval.Value>>());
                            string r;
                            try { bool v = RuleEval.evalRule(ctx, ruleList[i]); r = v ? "true" : "false"; if (v) nTrue++; else nFalse++; }
                            catch (Exception ex) { r = Exc(ex); nExc++; }
                            nEval++;
                            var cached = string.Join(";", ctx.dataValues.OrderBy(kv => kv.Key, StringComparer.Ordinal)
                                .Select(kv => kv.Key + "=" + (kv.Value == null ? "None" : RuleEval.pprintValue(kv.Value.Value))));
                            w.WriteLine($"E|{rel}|{s}|{i}|{r}|{cached}");
                        }
                        string res;
                        try { res = rs.Evaluate(data) ?? "<default>"; }
                        catch (Exception ex) { res = Exc(ex); }
                        w.WriteLine($"R|{rel}|{s}|{res}");
                    }
                }
            }
            int nSynth = Synthetic(w);
            w.WriteLine($"# synthetic rules {nSynth} (every intrinsic over every literal type pair, nested and/or/not, invalid rules)");
            w.WriteLine($"# files {files.Count}, parse errors {nParseErr}, rules {nRules}, rule evaluations {nEval}: true {nTrue}, false {nFalse}, exception {nExc}");
        }
        return 0;
    }

    // Every function of the symbol table applied to literal operands of every type, plus rules
    // that must fail (unknown function / element / literal type, non-Boolean rule result).
    static int Synthetic(StreamWriter w)
    {
        string[] operands =
        {
            "<Literal type='Number'><Value>3</Value></Literal>", "<Literal type='Number'><Value>-2</Value></Literal>",
            "<Literal type='Number'><Value>2.5</Value></Literal>", "<Literal type='Number'><Value>0</Value></Literal>",
            "<Literal type='Number'><Value>0.0</Value></Literal>", "<Literal type='Number'><Value>x1</Value></Literal>",
            "<Literal type='String'><Value>abc</Value></Literal>", "<Literal type='String'><Value>ab</Value></Literal>",
            "<Literal type='String'><Value>a.c</Value></Literal>", "<Literal type='String'><Value></Value></Literal>",
            "<Literal type='Keyword'><Value>LDL</Value></Literal>",
            "<Literal type='Date'><Value>01/02/2016</Value></Literal>", "<Literal type='Date'><Value>2016-01-03</Value></Literal>",
            "<Literal type='Date'><Value>not a date</Value></Literal>",
            "<Literal type='Time'><Value>08:58:00</Value></Literal>", "<Literal type='Time'><Value>23:00</Value></Literal>",
            "<Literal type='Time'><Value>8:58 AM</Value></Literal>",
            "<Literal type='Boolean'><Value>true</Value></Literal>", "<Literal type='Boolean'><Value>False</Value></Literal>",
            "<Literal type='Boolean'><Value>maybe</Value></Literal>",
            "<Literal type='StringList'><Value>a, b ,c</Value></Literal>", "<Literal type='StringList'><Value>c</Value></Literal>",
            "<Literal type='StringList'><Value></Value></Literal>",
        };
        var names = RulesetDef.symtab.Keys.OrderBy(k => k, StringComparer.Ordinal).ToList();
        var cases = new List<string>();
        foreach (var n in names)
        {
            var e = RulesetDef.symtab[n];
            if (e.IsUnaryFnEntry)
                foreach (var a in operands) cases.Add($"<Function name='{n}'>{a}</Function>");
            else
                foreach (var a in operands) foreach (var b in operands) cases.Add($"<Function name='{n}'>{a}<GuiProperties/>{b}</Function>");
        }
        cases.Add("<Function name='and'><Function name='not'><Literal type='Boolean'><Value>true</Value></Literal></Function><Literal type='Number'><Value>1</Value></Literal></Function>");
        cases.Add("<Function name='or'><Literal type='Boolean'><Value>true</Value></Literal><Literal type='Number'><Value>1</Value></Literal></Function>");
        cases.Add("<Function name='or'><Literal type='Boolean'><Value>false</Value></Literal><Function name='and'><Literal type='Boolean'><Value>true</Value></Literal><Literal type='Boolean'><Value>true</Value></Literal></Function></Function>");
        cases.Add("<Function name='nosuchfn'><Literal type='Number'><Value>1</Value></Literal></Function>");
        cases.Add("<Function name='not'><Bogus/></Function>");
        cases.Add("<Function name='not'><Literal type='Color'><Value>red</Value></Literal></Function>");
        cases.Add("<Function name='if'><Literal type='Number'><Value>1</Value></Literal></Function>");
        cases.Add("<Function name='if'><Literal type='StringList'><Value>a,b</Value></Literal></Function>");
        cases.Add("<Function name='if'><Field source='s' name='a.b' type='Number'/></Function>");
        cases.Add("<Function name='exists'><Literal type='String'><Value>s</Value></Literal><Literal type='String'><Value>a.b</Value></Literal></Function>");
        cases.Add("<Function name='and'><Literal type='Boolean'><Value>true</Value></Literal></Function>");
        int i = 0;
        foreach (var c in cases)
        {
            string xml = $"<Product><Ruleset><Rule><Code>{c}</Code><Result>r{i}</Result></Rule></Ruleset></Product>";
            string r;
            try
            {
                using (IRuleset<string> rs = XmlParser.parseRulesetXml(xml, "Result", n => n.InnerText))
                    r = rs.Evaluate(null) ?? "<default>";
            }
            catch (Exception ex) { r = Exc(ex); }
            string pp;
            try
            {
                var d = new XmlDocument(); d.LoadXml(xml);
                pp = RuleEval.pprintExpr(XmlParser.loadRuleExprFromXml(RulesetDef.symtab, (XmlElement)d.SelectSingleNode("//Code")));
            }
            catch (Exception ex) { pp = Exc(ex); }
            w.WriteLine($"S|{i}|{c}|{pp}|{r}");
            i++;
        }
        return cases.Count;
    }

    static string Exc(Exception ex) => "EXC " + ex.GetType().FullName + ": " + ex.Message.Replace("\r", "\\r").Replace("\n", "\\n");

    // The result element: the child of the first <Rule> that is not <Code> (PlaylistProps, ConfigDef, Results).
    static string ResultName(XmlDocument doc)
    {
        var rule = doc.SelectSingleNode("//Ruleset[position() = 1]/Rule");
        if (rule == null) return "Result";
        foreach (XmlNode c in rule.ChildNodes)
            if (c.NodeType == XmlNodeType.Element && c.Name != "Code") return c.Name;
        return "Result";
    }

    static List<(string src, string name, string type)> Fields(XmlDocument doc)
    {
        var l = new List<(string, string, string)>();
        foreach (XmlElement f in doc.SelectNodes("//Ruleset//Code//Field"))
            l.Add((f.GetAttribute("source"), f.GetAttribute("name"), f.GetAttribute("type")));
        // exists(source, name) refers to fields through two String literals
        foreach (XmlElement fn in doc.SelectNodes("//Ruleset//Code//Function[@name='exists']"))
        {
            var vals = fn.SelectNodes("Literal/Value");
            if (vals.Count == 2) l.Add((vals[0].InnerText, vals[1].InnerText, "String"));
        }
        return l.Distinct().ToList();
    }

    static Dictionary<string, List<string>> Literals(XmlDocument doc)
    {
        var d = new Dictionary<string, List<string>>();
        foreach (XmlElement lit in doc.SelectNodes("//Ruleset//Code//Literal"))
        {
            string t = lit.GetAttribute("type");
            if (!d.TryGetValue(t, out var l)) d[t] = l = new List<string>();
            l.Add(lit.SelectSingleNode("Value")?.InnerText ?? "");
        }
        return d;
    }

    static int Seed(string rel, int s)
    {
        uint h = 2166136261;
        foreach (char c in rel.ToLowerInvariant()) { h ^= c; h *= 16777619; }
        return (int)(h ^ (uint)(s * 7919));
    }

    static string[] Words = { "", "LDL", "National", "Longform", "LocalsAreTurnedOff", "TX", "CA", "abc", "Y", "N", "true", "false", "1", "0" };

    static Dictionary<string, XmlDocument> MakeData(XmlDocument rulesDoc, List<(string src, string name, string type)> fields, Dictionary<string, List<string>> lits, int seed)
    {
        var rnd = new Random(seed);
        var data = new Dictionary<string, XmlDocument>();
        var sources = new HashSet<string>(fields.Select(f => f.src));
        foreach (XmlElement r in rulesDoc.SelectNodes("//Ruleset//DataRefs/Ref")) sources.Add(r.GetAttribute("name"));
        foreach (var src in sources.OrderBy(x => x, StringComparer.Ordinal))
        {
            if (rnd.Next(20) == 0) continue;                       // the whole document missing
            var d = new XmlDocument();
            d.AppendChild(d.CreateElement("Data"));
            data[src] = d;
        }
        foreach (var f in fields)
        {
            if (!data.TryGetValue(f.src, out var d)) continue;
            if (rnd.Next(10) == 0) continue;                       // field missing
            XmlElement cur = d.DocumentElement;
            foreach (var part in f.name.Split('.'))
            {
                if (part.Length == 0 || !XmlReaderIsName(part)) { cur = null; break; }
                var next = cur.SelectSingleNode(part) as XmlElement;
                if (next == null) { next = d.CreateElement(part); cur.AppendChild(next); }
                cur = next;
            }
            if (cur == null || cur.HasChildNodes) continue;
            cur.InnerText = MakeValue(f.type, lits, rnd);
        }
        return data;
    }

    static bool XmlReaderIsName(string s) { try { XmlConvert.VerifyName(s); return true; } catch { return false; } }

    static string Pick(List<string> l, Random rnd) => l == null || l.Count == 0 ? null : l[rnd.Next(l.Count)];

    static string MakeValue(string type, Dictionary<string, List<string>> lits, Random rnd)
    {
        lits.TryGetValue(type, out var l);
        int k = rnd.Next(12);
        if (k == 0) return "";                                     // empty text
        if (k == 1) return Words[rnd.Next(Words.Length)];          // anything
        switch (type)
        {
            case "Number":
            {
                var p = Pick(l, rnd);
                if (p != null && rnd.Next(2) == 0)
                {
                    if (double.TryParse(p, NumberStyles.Float, CultureInfo.InvariantCulture, out var v))
                        switch (rnd.Next(4))
                        {
                            case 0: return p;
                            case 1: return ((long)v + 1).ToString(CultureInfo.InvariantCulture);
                            case 2: return ((long)v - 1).ToString(CultureInfo.InvariantCulture);
                            default: return (v + 0.5).ToString(CultureInfo.InvariantCulture);
                        }
                    return p;
                }
                return rnd.Next(3) == 0 ? (rnd.NextDouble() * 200 - 50).ToString("0.###", CultureInfo.InvariantCulture) : (rnd.Next(150) - 20).ToString(CultureInfo.InvariantCulture);
            }
            case "Time":
            {
                var p = Pick(l, rnd);
                if (p != null && rnd.Next(2) == 0 && DateTime.TryParse(p, out var t))
                    return t.AddMinutes(rnd.Next(-2, 3)).ToString("HH:mm:ss");
                return new DateTime(2000, 1, 1).AddSeconds(rnd.Next(86400)).ToString(rnd.Next(2) == 0 ? "HH:mm:ss" : "h:mm tt", CultureInfo.InvariantCulture);
            }
            case "Date":
            {
                var p = Pick(l, rnd);
                if (p != null && rnd.Next(2) == 0 && DateTime.TryParse(p, out var t))
                    return t.AddDays(rnd.Next(-2, 3)).ToString("MM/dd/yyyy", CultureInfo.InvariantCulture);
                return new DateTime(2016, 1, 1).AddDays(rnd.Next(800)).ToString(rnd.Next(2) == 0 ? "MM/dd/yyyy" : "yyyy-MM-ddTHH:mm:ss", CultureInfo.InvariantCulture);
            }
            case "Boolean":
                return new[] { "true", "false", "True", "False", "yes" }[rnd.Next(5)];
            case "StringList":
            {
                var items = (l ?? new List<string>()).SelectMany(x => x.Split(',')).Select(x => x.Trim()).Concat(Words).ToList();
                int n = rnd.Next(1, 4);
                return string.Join(rnd.Next(2) == 0 ? "," : ", ", Enumerable.Range(0, n).Select(_ => items[rnd.Next(items.Count)]));
            }
            default:                                               // String, Keyword
            {
                var p = Pick(l, rnd);
                if (p != null && rnd.Next(3) != 0) return rnd.Next(5) == 0 ? p + "x" : p;
                return Words[rnd.Next(Words.Length)];
            }
        }
    }
}
