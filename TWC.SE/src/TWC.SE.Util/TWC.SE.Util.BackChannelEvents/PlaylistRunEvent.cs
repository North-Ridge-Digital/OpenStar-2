using System;
using System.Xml;
using TWC.Util.Logging;

namespace TWC.SE.Util.BackChannelEvents;

public class PlaylistRunEvent : AppEvent
{
	private string playlistId;

	private string timecode;

	public PlaylistRunEvent(string playlistId, string timecode)
		: base("playlist-run")
	{
		this.playlistId = playlistId;
		this.timecode = timecode;
	}

	public override XmlDocument GenerateEventInfo()
	{
		try
		{
			base.GenerateEventInfo();
			AppendAttribute("playlistId", playlistId);
			AppendAttribute("timecode", timecode);
		}
		catch (Exception ex)
		{
			Log.Error("Exception logging PlaylistRunEvent: " + ex);
		}
		return base.EventData;
	}
}
