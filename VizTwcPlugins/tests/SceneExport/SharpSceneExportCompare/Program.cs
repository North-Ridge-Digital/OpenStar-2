// SharpSceneExportCompare: drives SharpSceneExport.dll (whichever copy sits next to this exe)
// against an in-memory fake Viz scene implementing the ISceneExport interfaces, and writes every
// file and string it produces into <outDir>. run_sceneexport.py runs it once with the original
// ISceneExport.dll/SharpSceneExport.dll and once with the rebuilt ones and diffs the outputs.
//
// The fake scene deliberately contains no I2* plugins, no alpha/blend/dynamic textures and
// well-formed metadata: SharpSceneExport.Save shows a MessageBox (DefaultDesktopOnly) on a
// foreground thread whenever it collected validation errors, which must not happen in a test.
// The harness exits through Environment.Exit in any case.
using System;
using System.Collections.Generic;
using System.IO;
using System.Text;
using ISceneExport;

internal static class Program
{
    internal static readonly StringBuilder Trace = new StringBuilder();

    private static int Main(string[] args)
    {
        if (args.Length != 1)
        {
            Console.Error.WriteLine("usage: SharpSceneExportCompare <outDir>");
            return 2;
        }
        string outDir = Path.GetFullPath(args[0]);
        Directory.CreateDirectory(outDir);
        int rc = 0;
        try
        {
            Run(outDir);
        }
        catch (Exception ex)
        {
            Trace.AppendLine("! " + ex.GetType().FullName + ": " + ex.Message);
            rc = 1;
        }
        File.WriteAllText(Path.Combine(outDir, "trace.txt"), Trace.ToString());
        Environment.Exit(rc);
        return rc;
    }

    private static void Step(string name, Func<string> action)
    {
        Trace.AppendLine("> " + name);
        try
        {
            string result = action();
            if (result != null)
                Trace.AppendLine("  = " + result.Replace("\r", "\\r").Replace("\n", "\\n").Replace("\t", "\\t"));
        }
        catch (Exception ex)
        {
            Trace.AppendLine("  ! " + ex.GetType().FullName + ": " + ex.Message);
        }
    }

    private static void Run(string outDir)
    {
        string scenePath = Path.Combine(outDir, "Scene1");
        FakeScene scene = FakeScene.Build(scenePath);
        FakeExporter host = new FakeExporter(scene);

        global::SharpSceneExport.SharpSceneExport export = null;
        Step("ctor (no saved refs)", () => { export = new global::SharpSceneExport.SharpSceneExport(host); return null; });
        Step("Save 1", () => export.Save(scenePath, 0.125f, 0.25f, 0.5f, 0.375f));
        Step("Resolution", () => export.Resolution.ToString());
        Step("Dump", () => { export.Dump(); return null; });
        Step("DumpFull", () => { export.DumpFull(); return null; });
        Step("FixTextures", () => { export.FixTextures(); return null; });
        Step("GetMetadata", () => export.GetMetadata());
        foreach (string f in new[] { "_SceneRefs.xml", "_SceneLayout.xml", "_SceneDataGraph.xml" })
            if (File.Exists(scenePath + f))
                File.Copy(scenePath + f, scenePath + ".save1" + f, true);

        // A second exporter reads the refs saved by the first (constructor path), then saves again.
        global::SharpSceneExport.SharpSceneExport export2 = null;
        Step("ctor (saved refs)", () => { export2 = new global::SharpSceneExport.SharpSceneExport(host); return null; });
        Step("Save 2", () => export2.Save(scenePath, 0f, 0f, 1f, 1f));
        // SDPath is not run: it writes c:\temp\VIZRenamePaths.log (and throws when C:\Temp is missing).
    }
}

internal sealed class FakeExporter : ISceneExporter
{
    private readonly FakeScene scene;
    public FakeExporter(FakeScene scene) { this.scene = scene; }
    public IScene Scene => scene;
    public IScene GetScene(string path) { Program.Trace.AppendLine("  GetScene(" + path + ")"); return null; }
    public void Log(string msg) { Program.Trace.AppendLine("  Log(" + msg.Replace("\a", "\\a") + ")"); }
}

internal sealed class FakeImage : IImage
{
    public string ImagePath;
    public int Width => 256;
    public int Height => 128;
    public string Path => ImagePath;
    public string AlphaPath => "";
    public string BlendPath => "";
    public string DynamicScenePath => "";
}

internal sealed class FakeTexture : ITexture
{
    public FakeImage FakeImage;
    public TextureOptimization Optimization { set { Program.Trace.AppendLine("  Texture.Optimization = " + value); } }
    public TextureCompression Compression { get; set; }
    public IImage Image => FakeImage;
    public int ImageWidth => FakeImage.Width;
    public int ImageHeight => FakeImage.Height;
}

internal sealed class FakeContainer : IContainer
{
    public string name;
    public int id;
    public bool visible = true;
    public FakeScene scene;
    public FakeContainer parent;
    public readonly List<FakeContainer> children = new List<FakeContainer>();
    public readonly Dictionary<string, Dictionary<string, object>> plugins = new Dictionary<string, Dictionary<string, object>>();
    public FakeTexture texture;
    public string geomPath = "";
    public string geomPlugin = "";
    public IDirector director;

    public FakeContainer Add(FakeContainer child)
    {
        child.parent = this;
        child.scene = scene;
        children.Add(child);
        return child;
    }

    public FakeContainer Plugin(string plugin, params object[] nameValues)
    {
        Dictionary<string, object> p = new Dictionary<string, object>();
        for (int i = 0; i + 1 < nameValues.Length; i += 2)
            p[(string)nameValues[i]] = nameValues[i + 1];
        plugins[plugin] = p;
        return this;
    }

    private List<FakeContainer> Siblings => parent != null ? parent.children : scene.roots;

    public string Name => name;
    public string Path
    {
        get
        {
            string p = (Siblings.IndexOf(this) + 1).ToString();
            return parent != null ? parent.Path + "/" + p : p;
        }
    }
    public string ImagePath => texture?.Image?.Path;
    public string ImageAlphaPath => texture?.Image?.AlphaPath;
    public string ImageBlendPath => texture?.Image?.BlendPath;
    public string FontPath => plugins.ContainsKey("Text") ? (string)plugins["Text"]["font"] : "";
    public string GeomPath => geomPath;
    public string GeomPlugin => geomPlugin;
    public string DynamicTextureScenePath => texture?.Image?.DynamicScenePath;
    public int Id => id;
    public bool Valid => true;
    public bool Visible => visible;
    public IScene Scene => scene;
    public IContainer Parent => parent;
    public IContainer FirstChild => children.Count > 0 ? children[0] : null;
    public IContainer NextSibling
    {
        get
        {
            int i = Siblings.IndexOf(this);
            return i + 1 < Siblings.Count ? Siblings[i + 1] : null;
        }
    }
    public IList<IContainer> Children => children.ConvertAll<IContainer>(c => c);
    public IDirector Director => director;
    public ScreenBoudingBox ScreenBoudingBox => new ScreenBoudingBox { X = 10, Y = 20, Width = 300, Height = 40 };
    public IList<string> FunctionPlugins => new List<string>(plugins.Keys);
    public int ImageWidth => texture != null ? texture.ImageWidth : 0;
    public int ImageHeight => texture != null ? texture.ImageHeight : 0;
    public ITexture Texture => texture;

    public bool SendCmd(string cmd) { Program.Trace.AppendLine("  SendCmd(" + cmd + ")"); return true; }
    public bool HasPlugin(string pluginName) => plugins.ContainsKey(pluginName);
    public object GetPluginValue(string pluginName, string paramName)
    {
        Dictionary<string, object> p;
        object v;
        if (plugins.TryGetValue(pluginName, out p) && p.TryGetValue(paramName, out v))
            return v;
        return null;
    }
    public bool SetPluginValue(string pluginName, string paramName, object value)
    {
        Program.Trace.AppendLine("  SetPluginValue(" + Path + ", " + pluginName + ", " + paramName + ", " + value + ")");
        if (!plugins.ContainsKey(pluginName))
            return false;
        plugins[pluginName][paramName] = value;
        return true;
    }
    public override string ToString() => Path;
}

internal sealed class FakeEvent : IDirectorEvent
{
    public string Name { get; set; }
    public uint Frame { get; set; }
    public uint Duration { get; set; }
    public DirectorEventType Type { get; set; }
    public DirectorEventDirection Direction { get; set; }
}

internal sealed class FakeClip : IDirectorSoundClip
{
    public string FileName { get; set; }
    public uint Frame { get; set; }
    public uint Duration { get; set; }
    public float ClipStartOffset { get; set; }
    public float ClipEndOffset { get; set; }
}

internal sealed class FakeTrack : IDirectorSoundTrack
{
    public string Name { get; set; }
    public int Channel { get; set; }
    public IList<IDirectorSoundClip> Clips { get; set; }
}

internal sealed class FakeDirector : IDirector
{
    public bool Valid => true;
    public string Name { get; set; }
    public uint Start { get; set; }
    public uint Duration { get; set; }
    public IList<IDirectorEvent> Events { get; set; }
    public IList<IDirectorSoundTrack> Tracks { get; set; }
    public IScene Scene { get; set; }
}

internal sealed class FakeStage : IStage
{
    public List<IDirector> directors = new List<IDirector>();
    public FakeScene scene;
    public bool Valid => true;
    public IList<IDirector> Directors => directors;
    public IScene Scene => scene;
    public IDirector FindDirector(string name) => directors.Find(d => d.Name == name);
}

internal sealed class FakeScene : IScene
{
    public readonly List<FakeContainer> roots = new List<FakeContainer>();
    private readonly string path;
    private readonly FakeStage stage = new FakeStage();
    private readonly Dictionary<string, object> exportParams = new Dictionary<string, object>();
    private int nextId = 100;

    private FakeScene(string path) { this.path = path; stage.scene = this; }

    private FakeContainer New(string name) => new FakeContainer { name = name, id = nextId++, scene = this };

    public static FakeScene Build(string path)
    {
        FakeScene s = new FakeScene(path);
        s.exportParams["Resolution"] = 0;
        s.exportParams["Metadata"] = "SceneType=Test;BoxWidth=980; Note = a=b ;Empty=;Semi=x/;y";

        FakeDirector main = new FakeDirector
        {
            Name = "Default", Start = 0, Duration = 150, Scene = s,
            Events = new List<IDirectorEvent>
            {
                new FakeEvent { Name = "pause1", Frame = 30, Duration = 0, Type = DirectorEventType.Pause, Direction = DirectorEventDirection.Normal },
                new FakeEvent { Name = "stop", Frame = 149, Duration = 0, Type = DirectorEventType.Stop, Direction = DirectorEventDirection.Both },
            },
            Tracks = new List<IDirectorSoundTrack>
            {
                new FakeTrack { Name = "Track 1", Channel = 1, Clips = new List<IDirectorSoundClip>
                {
                    new FakeClip { FileName = "audio\\intro.wav", Frame = 15, Duration = 75, ClipStartOffset = 0f, ClipEndOffset = 2.5f },
                } },
            },
        };
        s.stage.directors.Add(main);
        s.stage.directors.Add(new FakeDirector { Name = "Out", Start = 150, Duration = 30, Scene = s, Events = new List<IDirectorEvent>(), Tracks = new List<IDirectorSoundTrack>() });

        FakeContainer root = s.New("root");
        root.scene = s;
        s.roots.Add(root);
        root.director = main;

        FakeContainer data = root.Add(s.New("data"));
        data.Plugin("DataObject", "TypeStr", "LocalTextLabel", "FieldName", "obs",
            "Fields", "#FIELDS\nFIELDXXX(title)\nFIELDXXX(icon_code)\nFIELDXXX(#hidden)\nshort");
        data.Add(s.New("title")).Plugin("Text", "font", "font/Fonts/Interstate-Bold", "text", "Hello World")
                                 .Plugin("DataText", "FieldName", " title ");
        FakeContainer icon = data.Add(s.New("icon"));
        icon.Plugin("DataImage", "FieldName", "icon_code", "Prefix", "I2/Icons/", "Suffix", "_large");
        icon.texture = new FakeTexture { FakeImage = new FakeImage { ImagePath = "image/I2/Icons/32" } };
        FakeContainer model = data.Add(s.New("model"));
        model.Plugin("Reference").Plugin("Data3DObject", "FieldName", "obj", "Prefix", "Objects/", "Suffix", "");
        model.geomPath = "geom/Objects/cloud";
        model.geomPlugin = "Reference";
        model.director = main;
        data.Add(s.New("action")).Plugin("DataAction", "FieldName", "title", "Action", "$(PARENT)/upper=$(title) $(icon_code);glob=1");
        data.Add(s.New("cond")).Plugin("DataCondition", "FieldName", "icon_code", "Action", "x=$(a)", "ElseEnable", true, "ElseAction", "y=$(b)");
        data.Add(s.New("pos")).Plugin("DataPosition", "FieldName", "obj");

        FakeContainer hidden = root.Add(s.New("hidden"));
        hidden.visible = false;
        hidden.Plugin("Text", "font", "font/Fonts/Hidden", "text", "not dumped").Plugin("DataText", "FieldName", "h");

        FakeContainer logo = root.Add(s.New("logo"));
        logo.texture = new FakeTexture { FakeImage = new FakeImage { ImagePath = "image/Logos/twc" } };
        logo.geomPlugin = "Rectangle";

        FakeContainer label = s.New("second root");
        s.roots.Add(label);
        label.Plugin("Text", "font", "font/Fonts/Other", "text", "Static label");
        return s;
    }

    public string Name => "TEST/Scene1";
    public string Path => path;
    public bool Valid => true;
    public IStage Stage => stage;
    public WindowSize WindowSize => new WindowSize { Width = 1920, Height = 1080 };
    public IContainer Root => roots[0];

    public IContainer GetContainer(string p)
    {
        IContainer container = Root;
        string[] parts = p.Split('/');
        for (int i = 0; i < parts.Length; i++)
        {
            int n = int.Parse(parts[i]);
            while (container != null && --n > 0)
                container = container.NextSibling;
            if (container != null && i + 1 < parts.Length)
                container = container.FirstChild;
        }
        return container;
    }

    public bool HasPlugin(string pluginName) => pluginName == "I2SceneExport";
    public object GetPluginValue(string pluginName, string paramName)
    {
        object v;
        return pluginName == "I2SceneExport" && exportParams.TryGetValue(paramName, out v) ? v : null;
    }
    public bool SetPluginValue(string pluginName, string paramName, object value)
    {
        Program.Trace.AppendLine("  Scene.SetPluginValue(" + pluginName + ", " + paramName + ", " + value + ")");
        return false;
    }
    public void AddFile(string fileName) { Program.Trace.AppendLine("  AddFile(" + System.IO.Path.GetFileName(fileName) + ")"); }
    public void RemoveFile(string fileName) { Program.Trace.AppendLine("  RemoveFile(" + System.IO.Path.GetFileName(fileName) + ")"); }
    public void RemoveAllFiles() { Program.Trace.AppendLine("  RemoveAllFiles()"); }
    public void Close() { }
}
