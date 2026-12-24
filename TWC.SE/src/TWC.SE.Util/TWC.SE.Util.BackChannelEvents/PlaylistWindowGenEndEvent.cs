using System;
using System.Xml;
using TWC.Util.Logging;

namespace TWC.SE.Util.BackChannelEvents;

public class PlaylistWindowGenEndEvent : PlaylistWindowEvent
{
	private bool success;

	public PlaylistWindowGenEndEvent(string window, string theme, bool success)
		: base("playlist-window-gen-end", window, theme)
	{
		this.success = success;
	}

	public override XmlDocument GenerateEventInfo()
	{
		try
		{
			base.GenerateEventInfo();
			AppendAttribute("success", Convert.ToString(success));
		}
		catch (Exception ex)
		{
			Log.Error("Exception logging event: " + ex);
		}
		return base.EventData;
	}
}
