using System;
using System.Collections.Generic;
using System.Xml;
using TWC.Util.Logging;

namespace TWC.SE.Util.BackChannelEvents;

public class PlaylistGenBeginEvent : AppEvent
{
	private string playlistId;

	private string flavors;

	public PlaylistGenBeginEvent(string playlistId, string flavors)
		: base("playlist-gen-begin")
	{
		this.playlistId = playlistId;
		this.flavors = flavors;
	}

	public PlaylistGenBeginEvent(string playlistId, IEnumerable<string> flavors)
		: base("playlist-gen-begin")
	{
		this.playlistId = playlistId;
		if (flavors != null)
		{
			this.flavors = string.Join(", ", flavors);
		}
	}

	public override XmlDocument GenerateEventInfo()
	{
		try
		{
			base.GenerateEventInfo();
			AppendAttribute("playlistId", playlistId);
			AppendAttribute("flavors", flavors);
		}
		catch (Exception ex)
		{
			Log.Error("Exception logging event: " + ex);
		}
		return base.EventData;
	}
}
