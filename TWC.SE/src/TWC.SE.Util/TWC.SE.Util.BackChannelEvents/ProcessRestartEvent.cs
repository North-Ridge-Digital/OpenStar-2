using System;
using System.Xml;
using TWC.Util.Logging;

namespace TWC.SE.Util.BackChannelEvents;

public class ProcessRestartEvent : AppEvent
{
	private string processName;

	public ProcessRestartEvent(string processName)
		: base("process-restart")
	{
		this.processName = processName;
	}

	public override XmlDocument GenerateEventInfo()
	{
		try
		{
			base.GenerateEventInfo();
			AppendAttribute("processName", processName);
		}
		catch (Exception ex)
		{
			Log.Error("Exception logging event {0}", ex);
		}
		return base.EventData;
	}
}
