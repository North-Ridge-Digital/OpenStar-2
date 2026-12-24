using System;

namespace Viz.Remoting;

public abstract class VizRemoteInterface : MarshalByRefObject
{
	public abstract Current Current { get; }

	public abstract Directory ImageRoot { get; }

	public abstract Directory SceneRoot { get; }

	public abstract Directory GeometryRoot { get; }

	public abstract Directory FontRoot { get; }

	public abstract Directory MaterialRoot { get; }

	public abstract PluginParameter CreatePluginParameter(string pluginName, string pluginParam);

	public abstract Image OpenImage(string path);

	public abstract Font OpenFont(string path);

	public abstract Scene OpenScene(string path);

	public abstract void Log(string msg);
}
