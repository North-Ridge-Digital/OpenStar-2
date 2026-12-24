using System.Xml;

namespace TWC.SE.Util.BackChannelEvents;

public abstract class StarBundleEvent : AppEvent
{
	private string name;

	private string version;

	public StarBundleEvent(string type, string name, string version)
		: base(type)
	{
		this.name = name;
		this.version = version;
	}

	public override XmlDocument GenerateEventInfo()
	{
		base.GenerateEventInfo();
		AppendAttribute("name", name);
		AppendAttribute("version", version);
		return base.EventData;
	}
}
