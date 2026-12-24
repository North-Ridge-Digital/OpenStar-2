using System;
using System.Xml;
using TWC.Util.Logging;

namespace TWC.SE.Util.BackChannelEvents;

public class PlaylistVizBeginEvent : AppEvent
{
	private string playlistId;

	public PlaylistVizBeginEvent(string playlistId)
		: base("playlist-viz-begin")
	{
		this.playlistId = playlistId;
	}

	public override XmlDocument GenerateEventInfo()
	{
		try
		{
			base.GenerateEventInfo();
			AppendAttribute("playlistId", playlistId);
		}
		catch (Exception ex)
		{
			Log.Error("Exception logging event: " + ex);
		}
		return base.EventData;
	}
}
