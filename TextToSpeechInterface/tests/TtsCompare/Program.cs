// TtsCompare: runs Synthesizer.TextToAudioFile from two TextToSpeechInterface.dll builds with the
// same arguments and compares TextToSpeechResult and the produced WAV files.
//
//   TtsCompare <original.dll> <rebuilt.dll> <workdir>       compare (spawns itself twice)
//   TtsCompare --synth <dll> <outdir> [repeat]               child: synthesize every case
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Text;
using Microsoft.Win32;

static class Program
{
    sealed class Case
    {
        public string Name; public int Rate; public int Volume; public string Voice; public string Text; public string Output;
    }

    const string Weather = "THE NATIONAL WEATHER SERVICE HAS ISSUED A SEVERE THUNNDERSTORM WARNING UNTIL 4:15 PM. " +
                           "WINND GUSTS TO 60 MILES PER HOUR, AND ONE HALF INCH HAIL ARE POSSIBLE.";

    // Output == null => "<outdir>\<Name>.wav"
    static List<Case> Cases() => new List<Case>
    {
        // the unit's I2AppConfig.xml: <TextToSpeechVoice rate="-2" volume="100" id="1">Microsoft Anna</TextToSpeechVoice>
        new Case { Name = "unit_anna",        Rate = -2, Volume = 100, Voice = "Microsoft Anna", Text = Weather },
        new Case { Name = "david",            Rate = 0,  Volume = 100, Voice = "Microsoft David Desktop", Text = Weather },
        new Case { Name = "zira_fast_quiet",  Rate = 3,  Volume = 50,  Voice = "Microsoft Zira Desktop", Text = "Partly cloudy tonight. Low 42." },
        new Case { Name = "empty_voice",      Rate = -10,Volume = 0,   Voice = "", Text = "Silence at volume zero." },
        new Case { Name = "null_voice",       Rate = 10, Volume = 100, Voice = null, Text = "Rate ten, default voice." },
        new Case { Name = "sapi_xml",         Rate = 0,  Volume = 100, Voice = "Microsoft Zira Desktop",
                   Text = "<voice required=\"Gender=Male\">Male voice</voice> then <rate absspeed=\"5\">fast</rate> <silence msec=\"300\"/> done." },
        new Case { Name = "lowercase_name",   Rate = 0,  Volume = 100, Voice = "microsoft zira desktop", Text = "Case test." },
        new Case { Name = "rate11_clamped",        Rate = 11, Volume = 100, Voice = "", Text = "x" },
        new Case { Name = "err_volume",       Rate = 0,  Volume = 101, Voice = "", Text = "x" },
        new Case { Name = "err_bindtofile",   Rate = 0,  Volume = 100, Voice = "", Text = "x", Output = "?:\\no\\such\\dir\\out.wav" },
        new Case { Name = "err_bad_xml",      Rate = 0,  Volume = 100, Voice = "", Text = "<rate absspeed=\"5\">unterminated" },
        new Case { Name = "null_text",        Rate = 0,  Volume = 100, Voice = "", Text = null },
        new Case { Name = "empty_text",       Rate = 0,  Volume = 100, Voice = "", Text = "" },
    };

    static int Main(string[] args)
    {
        if (args.Length >= 3 && args[0] == "--synth") return Synth(args[1], args[2], args.Length > 3 ? int.Parse(args[3]) : 1);
        if (args.Length == 3) return Compare(args[0], args[1], args[2]);
        Console.Error.WriteLine("usage: TtsCompare <original.dll> <rebuilt.dll> <workdir>");
        return 2;
    }

    static int Synth(string dll, string outDir, int repeat)
    {
        Directory.CreateDirectory(outDir);
        var asm = Assembly.LoadFrom(dll);
        var synthType = asm.GetType("TextToSpeechInterface.Synthesizer", true);
        var method = synthType.GetMethod("TextToAudioFile");
        var log = new StringBuilder();
        for (int r = 0; r < repeat; r++)
            foreach (var c in Cases())
            {
                string output = c.Output ?? Path.Combine(outDir, c.Name + (r == 0 ? "" : "_r" + r) + ".wav");
                if (c.Output == null && File.Exists(output)) File.Delete(output);
                using (var synth = (IDisposable)Activator.CreateInstance(synthType))
                {
                    object res = method.Invoke(synth, new object[] { c.Rate, c.Volume, c.Voice, c.Text, output });
                    bool ok = (bool)res.GetType().GetField("Success").GetValue(res);
                    string msg = (string)res.GetType().GetField("LogMessage").GetValue(res);
                    log.AppendLine($"{c.Name}{(r == 0 ? "" : "_r" + r)}\t{ok}\t{msg}\t{(c.Output == null && File.Exists(output) ? new FileInfo(output).Length : -1)}");
                }
            }
        File.WriteAllText(Path.Combine(outDir, "results.tsv"), log.ToString());
        return 0;
    }

    static int Run(string dll, string outDir, int repeat)
    {
        var psi = new ProcessStartInfo(Assembly.GetExecutingAssembly().Location, $"--synth \"{dll}\" \"{outDir}\" {repeat}")
        { UseShellExecute = false };
        using (var p = Process.Start(psi)) { p.WaitForExit(); return p.ExitCode; }
    }

    static int Compare(string original, string rebuilt, string work)
    {
        string dirO = Path.Combine(work, "original"), dirR = Path.Combine(work, "rebuilt");
        foreach (var d in new[] { dirO, dirR }) if (Directory.Exists(d)) Directory.Delete(d, true);
        if (Run(original, dirO, 2) != 0 || Run(rebuilt, dirR, 2) != 0) { Console.WriteLine("child failed"); return 2; }

        Console.WriteLine("Installed SAPI voices (HKLM\\SOFTWARE\\Microsoft\\Speech\\Voices, 32-bit view):");
        using (var k = Registry.LocalMachine.OpenSubKey(@"SOFTWARE\Microsoft\Speech\Voices\Tokens"))
            foreach (var n in k?.GetSubKeyNames() ?? new string[0])
                using (var a = k.OpenSubKey(n + "\\Attributes"))
                    Console.WriteLine($"  {n}: Name={a?.GetValue("Name")}, Language={a?.GetValue("Language")}, Vendor={a?.GetValue("Vendor")}");
        Console.WriteLine();

        var ro = File.ReadAllLines(Path.Combine(dirO, "results.tsv")).Select(l => l.Split('\t')).ToDictionary(f => f[0]);
        var rr = File.ReadAllLines(Path.Combine(dirR, "results.tsv")).Select(l => l.Split('\t')).ToDictionary(f => f[0]);
        int failures = 0;
        foreach (var key in ro.Keys)
        {
            var a = ro[key]; var b = rr[key];
            bool resultSame = a[1] == b[1] && a[2] == b[2] && a[3] == b[3];
            string wav = "no file";
            if (a[3] != "-1" && b[3] != "-1")
            {
                byte[] wa = File.ReadAllBytes(Path.Combine(dirO, key + ".wav")), wb = File.ReadAllBytes(Path.Combine(dirR, key + ".wav"));
                int hdrA = DataOffset(wa), hdrB = DataOffset(wb);
                bool hdrSame = hdrA == hdrB && wa.Take(hdrA).SequenceEqual(wb.Take(hdrB));
                // SAPI (Zira/David desktop engines) leaves one sample near the end of some
                // utterances non-deterministic: it changes between two runs of the *same* DLL.
                // Tolerate at most one differing 16-bit sample; report it.
                var diffs = SampleDiffs(wa, hdrA, wb, hdrB);
                bool lengthSame = wa.Length == wb.Length;
                wav = $"{Describe(wa)}; header {(hdrSame ? "identical" : "DIFFERENT")} ({hdrA} bytes); " +
                      (diffs.Count == 0 && lengthSame ? "samples byte-identical"
                       : $"{diffs.Count} sample(s) differ (first at index {(diffs.Count > 0 ? diffs[0] : -1)})");
                if (!hdrSame || !lengthSame || diffs.Count > 1) resultSame = false;
            }
            else if (a[3] != b[3]) resultSame = false;
            if (!resultSame) failures++;
            Console.WriteLine($"[{(resultSame ? "SAME" : "DIFF")}] {key}: success={a[1]}/{b[1]} msg=\"{a[2]}\"{(a[2] == b[2] ? "" : " vs \"" + b[2] + "\"")} size={a[3]}/{b[3]}; {wav}");
        }
        Console.WriteLine();
        // determinism of SAPI itself: first vs repeat run of the same DLL
        int nondet = 0;
        foreach (var key in ro.Keys.Where(k => !k.EndsWith("_r1")))
        {
            string f0 = Path.Combine(dirO, key + ".wav"), f1 = Path.Combine(dirO, key + "_r1.wav");
            if (File.Exists(f0) && File.Exists(f1) && !File.ReadAllBytes(f0).SequenceEqual(File.ReadAllBytes(f1)))
            {
                byte[] a0 = File.ReadAllBytes(f0), a1 = File.ReadAllBytes(f1);
                var d = SampleDiffs(a0, DataOffset(a0), a1, DataOffset(a1));
                Console.WriteLine($"  original run-to-run: {key} differs from its repeat in {d.Count} sample(s), first at index {(d.Count > 0 ? d[0] : -1)}");
                nondet++;
            }
        }
        Console.WriteLine($"SAPI determinism (original, run 1 vs run 2): {(nondet == 0 ? "all WAVs byte-identical" : nondet + " WAVs differ")}");
        Console.WriteLine($"{ro.Count} comparisons, {failures} differences");
        return failures == 0 ? 0 : 1;
    }

    static List<int> SampleDiffs(byte[] a, int offA, byte[] b, int offB)
    {
        var list = new List<int>();
        int n = Math.Min(a.Length - offA, b.Length - offB) / 2;
        for (int i = 0; i < n; i++)
            if (a[offA + 2 * i] != b[offB + 2 * i] || a[offA + 2 * i + 1] != b[offB + 2 * i + 1]) list.Add(i);
        return list;
    }

    static int DataOffset(byte[] w)
    {
        for (int i = 12; i + 8 <= w.Length;)
        {
            string id = Encoding.ASCII.GetString(w, i, 4); int len = BitConverter.ToInt32(w, i + 4);
            if (id == "data") return i + 8;
            i += 8 + len + (len & 1);
        }
        return w.Length;
    }

    static string Describe(byte[] w)
    {
        if (w.Length < 36 || Encoding.ASCII.GetString(w, 0, 4) != "RIFF") return "not RIFF";
        int fmt = 12; while (Encoding.ASCII.GetString(w, fmt, 4) != "fmt ") fmt += 8 + BitConverter.ToInt32(w, fmt + 4);
        return $"fmt tag={BitConverter.ToUInt16(w, fmt + 8)} ch={BitConverter.ToUInt16(w, fmt + 10)} rate={BitConverter.ToInt32(w, fmt + 12)} bits={BitConverter.ToUInt16(w, fmt + 22)} data={w.Length - DataOffset(w)}B";
    }
}
