using System;
using System.Xml;
using TWC.Util.Logging;

namespace TWC.SE.Util.BackChannelEvents;

public class PlaylistVizEndEvent : AppEvent
{
	private string playlistId;

	private bool success;

	public PlaylistVizEndEvent(string playlistId, bool success)
		: base("playlist-viz-end")
	{
		this.playlistId = playlistId;
		this.success = success;
	}

	public override XmlDocument GenerateEventInfo()
	{
		try
		{
			base.GenerateEventInfo();
			AppendAttribute("playlistId", playlistId);
			AppendAttribute("success", Convert.ToString(success));
		}
		catch (Exception ex)
		{
			Log.Error("Exception logging event: " + ex);
		}
		return base.EventData;
	}
}
