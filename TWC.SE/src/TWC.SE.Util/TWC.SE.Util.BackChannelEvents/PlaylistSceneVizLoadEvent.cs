using System;
using System.Xml;
using TWC.Util.Logging;

namespace TWC.SE.Util.BackChannelEvents;

public class PlaylistSceneVizLoadEvent : AppEvent
{
	private string playlistId;

	private string windowId;

	private string scene;

	private bool success;

	public PlaylistSceneVizLoadEvent(string playlistId, string windowId, string scene, bool success)
		: base("playlist-scene-viz-load")
	{
		this.playlistId = playlistId;
		this.windowId = windowId;
		this.scene = scene;
		this.success = success;
	}

	public override XmlDocument GenerateEventInfo()
	{
		try
		{
			base.GenerateEventInfo();
			AppendAttribute("playlistId", playlistId);
			AppendAttribute("windowId", windowId);
			AppendAttribute("scene", scene);
			AppendAttribute("success", Convert.ToString(success));
		}
		catch (Exception ex)
		{
			Log.Error("Exception logging event: " + ex);
		}
		return base.EventData;
	}
}
