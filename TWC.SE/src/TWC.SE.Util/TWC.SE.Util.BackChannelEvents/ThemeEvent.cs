using System.Xml;

namespace TWC.SE.Util.BackChannelEvents;

public abstract class ThemeEvent : AppEvent
{
	private string flavor;

	public ThemeEvent(string type, string flavor)
		: base(type)
	{
		this.flavor = flavor;
	}

	public override XmlDocument GenerateEventInfo()
	{
		base.GenerateEventInfo();
		AppendAttribute("flavor", flavor);
		return base.EventData;
	}
}
