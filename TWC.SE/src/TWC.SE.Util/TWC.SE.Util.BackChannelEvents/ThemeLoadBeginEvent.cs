using System.Xml;

namespace TWC.SE.Util.BackChannelEvents;

public class ThemeLoadBeginEvent : ThemeEvent
{
	public ThemeLoadBeginEvent(string flavor)
		: base("theme-load-begin", flavor)
	{
	}

	public override XmlDocument GenerateEventInfo()
	{
		base.GenerateEventInfo();
		return base.EventData;
	}
}
