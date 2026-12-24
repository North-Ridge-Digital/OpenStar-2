using System.Xml;

namespace TWC.SE.Util.BackChannelEvents;

public class StarBundlePreProcessBeginEvent : StarBundleEvent
{
	private string scriptName;

	public StarBundlePreProcessBeginEvent(string name, string scriptName, string version)
		: base("bundle-pre-process-begin", name, version)
	{
		this.scriptName = scriptName;
	}

	public override XmlDocument GenerateEventInfo()
	{
		base.GenerateEventInfo();
		AppendAttribute("scriptName", scriptName);
		return base.EventData;
	}
}
