using System;
using System.Xml;
using TWC.Util.Logging;

namespace TWC.SE.Util.BackChannelEvents;

public class ThemeLoadEndEvent : ThemeEvent
{
	private string name;

	private bool success;

	public ThemeLoadEndEvent(string flavor, string name, bool success)
		: base("theme-load-end", flavor)
	{
		this.name = name;
		this.success = success;
	}

	public override XmlDocument GenerateEventInfo()
	{
		try
		{
			base.GenerateEventInfo();
			AppendAttribute("name", name);
			AppendAttribute("success", Convert.ToString(success));
		}
		catch (Exception ex)
		{
			Log.Error("Exception logging event: " + ex);
		}
		return base.EventData;
	}
}
