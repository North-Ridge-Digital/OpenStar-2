using System;
using System.Collections.Generic;
using System.Xml;
using TWC.Util.Logging;

namespace TWC.SE.Util.BackChannelEvents;

public class PlaylistGenEndEvent : AppEvent
{
	private string playlistId;

	private string flavors;

	private bool success;

	private XmlDocument playlist;

	public PlaylistGenEndEvent(string playlistId, string flavors, XmlDocument playlist, bool success)
		: base("playlist-gen-end")
	{
		this.playlistId = playlistId;
		this.flavors = flavors;
		this.playlist = playlist;
		this.success = success;
	}

	public PlaylistGenEndEvent(string playlistId, IEnumerable<string> flavors, XmlDocument playlist, bool success)
		: base("playlist-gen-end")
	{
		this.playlistId = playlistId;
		if (flavors != null)
		{
			this.flavors = string.Join(", ", flavors);
		}
		this.playlist = playlist;
		this.success = success;
	}

	public override XmlDocument GenerateEventInfo()
	{
		try
		{
			base.GenerateEventInfo();
			AppendAttribute("playlistId", playlistId);
			AppendAttribute("flavors", flavors);
			AppendAttribute("success", success.ToString());
			if (playlist != null)
			{
				base.EventData.DocumentElement.AppendChild(base.EventData.ImportNode(playlist.DocumentElement, deep: true));
			}
		}
		catch (Exception ex)
		{
			Log.Error("Exception logging event: " + ex);
		}
		return base.EventData;
	}
}
