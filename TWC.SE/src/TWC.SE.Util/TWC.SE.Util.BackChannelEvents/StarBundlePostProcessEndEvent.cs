using System;
using System.Xml;
using TWC.Util.Logging;

namespace TWC.SE.Util.BackChannelEvents;

public class StarBundlePostProcessEndEvent : StarBundleEvent
{
	private string scriptName;

	private bool success;

	public StarBundlePostProcessEndEvent(string fileName, string scriptName, string version, bool success)
		: base("bundle-post-process-end", fileName, version)
	{
		this.scriptName = scriptName;
		this.success = success;
	}

	public override XmlDocument GenerateEventInfo()
	{
		try
		{
			base.GenerateEventInfo();
			AppendAttribute("scriptName", scriptName);
			AppendAttribute("success", Convert.ToString(success));
		}
		catch (Exception ex)
		{
			Log.Error("Exception logging event: " + ex);
		}
		return base.EventData;
	}
}
