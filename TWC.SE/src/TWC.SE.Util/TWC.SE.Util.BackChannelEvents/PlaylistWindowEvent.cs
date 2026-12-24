using System;
using System.Xml;
using TWC.Util.Logging;

namespace TWC.SE.Util.BackChannelEvents;

public abstract class PlaylistWindowEvent : AppEvent
{
	private string window;

	private string theme;

	public PlaylistWindowEvent(string type, string window, string theme)
		: base(type)
	{
		this.window = window;
		this.theme = theme;
	}

	public override XmlDocument GenerateEventInfo()
	{
		try
		{
			base.GenerateEventInfo();
			AppendAttribute("window", window);
			AppendAttribute("theme", theme);
		}
		catch (Exception ex)
		{
			Log.Error("Exception logging event" + ex);
		}
		return base.EventData;
	}
}
