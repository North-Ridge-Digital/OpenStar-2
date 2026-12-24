using System;
using System.Xml;
using TWC.Util.Logging;

namespace TWC.SE.Util.BackChannelEvents;

public abstract class MachineEvent : AppEvent
{
	private string who;

	private string why;

	public MachineEvent(string type, string who, string why)
		: base(type)
	{
		this.who = who;
		this.why = why;
	}

	public override XmlDocument GenerateEventInfo()
	{
		try
		{
			base.GenerateEventInfo();
			AppendAttribute("who", who);
			AppendAttribute("why", why);
		}
		catch (Exception ex)
		{
			Log.Error("Exception generating event: " + ex);
		}
		return base.EventData;
	}
}
