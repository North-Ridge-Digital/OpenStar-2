using System.Xml;

namespace TWC.SE.Util.BackChannelEvents;

public class StarBundlePostProcessBeginEvent : StarBundleEvent
{
	private string scriptName;

	public StarBundlePostProcessBeginEvent(string name, string scriptName, string version)
		: base("bundle-post-process-begin", name, version)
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
