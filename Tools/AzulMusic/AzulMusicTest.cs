// Theme-override check: builds the Azul / AzulMusic playlists through the unit's own 7.4.5
// TWC.I2Libs PlaylistBuilder (unit DLLs staged beside this exe) against a root whose
// Managed tree carries the bundle's overrides (AzulMusic / AzulMusicOnce themes and the
// BackgroundMusic product with PlaylistProps + ref_2=audio/domestic/background) and checks:
//   * Flavor=domestic/Azul (visuals): stock windows 4,5,6,7,8, no Music window;
//   * Flavor=domestic/AzulMusic (the persistent bed): window id 1 (layer 2), PlaylistParameters
//     ReloadAndRepeat=True (RenderController auto-reloads it), one BackgroundMusic scene of
//     5160 frames (172 s = shortest track), LocalMultipleClipAudio ref resolved to a Track N
//     file in audio/domestic/background; a second build advances the DAL counter to the next track;
//   * Flavor=domestic/AzulMusicOnce (single-shot azul cue): window id 1, ReloadAndRepeat=False,
//     scene fitted to the 1950-frame visual duration.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;
using System.Threading;
using System.Xml;
using TWC.I2.PlaylistManagement;
using TWC.I2.Util.DataAccess;
using TWC.Util.Logging;
using IConfig = TWC.I2.Util.Config;

static class Program
{
    static string root, viz;

    static void Init(string rootArg, string vizArg)
    {
        root = rootArg; viz = vizArg;
        var en = CultureInfo.GetCultureInfo("en-US");
        Thread.CurrentThread.CurrentCulture = en;
        Thread.CurrentThread.CurrentUICulture = en;
        Log.ClearHandlers();
        Log.SetLogLevel(Log.EntryType.Info);
        Log.SetErrorProcessingMode(Log.ErrorProcessingMode.Continue);
        IConfig.RootPath = root;
        IConfig.VizRoot = viz;
        IConfig.MapsRoot = Path.Combine(root, "Maps");
        IConfig.AltVolatileRoot = Path.Combine(root, "AltVolatile");
        IConfig.Platform = IConfig.HeadendProvisionEnum.I2XD;
        IConfig.HeadendProvisionType = IConfig.HeadendProvisionEnum.I2XD;
        IConfig.MaxImageCuts = 1;
        Directory.CreateDirectory(Path.Combine(root, @"Data\DAL"));
    }

    static XmlDocument Build(string presentationId, string flavor, int duration, int iteration)
    {
        ProductConfig.ResetMachineConfig();
        using (var dal = new DataAccessLayer())
        {
            var pp = new PlaylistParameters(presentationId, flavor, duration, iteration, "");
            var b = new PlaylistBuilder(dal, pp);
            return b.GeneratePlaylist();
        }
    }

    static XmlElement FindMusicScene(XmlElement window)
    {
        if (window == null) return null;
        return (XmlElement)window.SelectSingleNode("Scenes/Scene[@path='domestic\\Azul\\Music\\BackgroundMusic']");
    }

    static string ChildText(XmlNode parent, string name, string fallback)
    {
        if (parent == null) return fallback;
        var node = parent.SelectSingleNode(name);
        return node == null ? fallback : node.InnerText;
    }

    static string ClipValue(XmlElement window)
    {
        var scene = FindMusicScene(window);
        if (scene == null) return null;
        var r = scene.SelectSingleNode("Refs/Ref[@type='LocalMultipleClipAudio']/LocalMultipleClipAudio/value");
        return r == null ? null : r.InnerText;
    }

    static int Main(string[] args)
    {
        if (args.Length != 2) { Console.Error.WriteLine("usage: AzulMusicTest <root> <viz>"); return 2; }
        var failures = new List<string>();
        Action<bool, string> check = (ok, what) => { Console.WriteLine((ok ? "PASS " : "FAIL ") + what); if (!ok) failures.Add(what); };
        var trackRe = new System.Text.RegularExpressions.Regex(@"^audio/domestic/background/Track (?:[1-9]|[12][0-9]|3[0-2])\.wav$");
        try
        {
            Init(args[0], args[1]);

            // 1. Visual Azul theme stays stock (no Music window).
            var visual = Build("azul_test", "domestic/Azul", 1950, 1);
            check(visual != null, "Azul visual playlist generated");
            if (visual != null)
            {
                var vw = visual.DocumentElement.SelectNodes("Window").Cast<XmlElement>().ToList();
                var vids = string.Join(",", vw.Select(w => w.GetAttribute("id")).ToArray());
                Console.WriteLine("Azul windows: " + vids);
                check(!vw.Any(w => w.GetAttribute("id") == "1") && !vw.Any(w => w.SelectSingleNode("Scenes/Scene[@path='domestic\\Azul\\Music\\BackgroundMusic']") != null),
                      "Azul visual theme has no Music window");
                check(vids == "4,5,7,8,6", "Azul visual windows are the stock 4,5,7,8,6");
            }

            // 2. Persistent music bed: ReloadAndRepeat, 5160-frame iterations, next track each build.
            var values = new List<string>();
            for (int run = 0; run < 2; run++)
            {
                var music = Build("azul_music", "domestic/AzulMusic", 5160, run);
                check(music != null, "AzulMusic playlist generated (run " + run + ")");
                if (music == null) continue;
                var paramsEl = music.DocumentElement.SelectSingleNode("PlaylistParameters");
                check(paramsEl != null && ChildText(paramsEl, "ReloadAndRepeat", "").ToLowerInvariant() == "true",
                      "AzulMusic playlist is ReloadAndRepeat=True (" + run + ")");
                var wins = music.DocumentElement.SelectNodes("Window").Cast<XmlElement>().ToList();
                check(wins.Count == 1 && wins[0].GetAttribute("id") == "1", "AzulMusic has only window id 1 (layer 2)");
                var w = wins.FirstOrDefault();
                check(FindMusicScene(w) != null, "AzulMusic has the BackgroundMusic scene");
                var refs = w == null ? null : w.SelectNodes("SceneSequence/SceneRef");
                var sr = refs != null && refs.Count == 1 ? (XmlElement)refs[0] : null;
                check(sr != null && sr.GetAttribute("duration") == "5160", "AzulMusic scene is 5160 frames (172 s)");
                check(music.DocumentElement.GetAttribute("totalDuration") == "5160", "AzulMusic totalDuration 5160");
                var value = ClipValue(w);
                Console.WriteLine("  music clip value: " + value);
                check(value != null && trackRe.IsMatch(value), "AzulMusic clip is audio/domestic/background/Track N.wav");
                values.Add(value);
            }
            if (values.Count == 2) check(values[0] != values[1], "DAL counter advances to the next track between iterations");

            // 3. Single-shot music for a non-loop azul cue: fitted to the visual duration.
            var once = Build("azul_music_once", "domestic/AzulMusicOnce", 1950, 0);
            check(once != null, "AzulMusicOnce playlist generated");
            if (once != null)
            {
                var paramsEl = once.DocumentElement.SelectSingleNode("PlaylistParameters");
                check(paramsEl == null || ChildText(paramsEl, "ReloadAndRepeat", "false").ToLowerInvariant() == "false",
                      "AzulMusicOnce playlist is not ReloadAndRepeat");
                var wins = once.DocumentElement.SelectNodes("Window").Cast<XmlElement>().ToList();
                check(wins.Count == 1 && wins[0].GetAttribute("id") == "1", "AzulMusicOnce has only window id 1");
                var refs = wins.Count == 1 ? wins[0].SelectNodes("SceneSequence/SceneRef") : null;
                var sr = refs != null && refs.Count == 1 ? (XmlElement)refs[0] : null;
                check(sr != null && sr.GetAttribute("duration") == "1950", "AzulMusicOnce scene is fitted to the 1950-frame cue");
                var value = ClipValue(wins.FirstOrDefault());
                Console.WriteLine("  once music clip value: " + value);
                check(value != null && trackRe.IsMatch(value), "AzulMusicOnce clip is audio/domestic/background/Track N.wav");
            }
        }
        catch (Exception e)
        {
            Console.WriteLine("EXCEPTION " + e);
            failures.Add("exception");
        }
        Console.WriteLine(failures.Count == 0 ? "ALL PASS" : failures.Count + " FAILED");
        return failures.Count == 0 ? 0 : 1;
    }
}
