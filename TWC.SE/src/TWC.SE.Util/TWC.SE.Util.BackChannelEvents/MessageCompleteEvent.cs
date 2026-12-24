using System;
using System.Xml;
using TWC.Util.Logging;

namespace TWC.SE.Util.BackChannelEvents;

public class MessageCompleteEvent : AppEvent
{
	private uint msgid;

	private bool timeout;

	private uint size;

	public MessageCompleteEvent(uint msgid, bool timeout, uint size)
		: base("message-complete")
	{
		this.msgid = msgid;
		this.timeout = timeout;
		this.size = size;
	}

	public override XmlDocument GenerateEventInfo()
	{
		try
		{
			base.GenerateEventInfo();
			AppendAttribute("msgid", Convert.ToString(msgid));
			AppendAttribute("timeout", Convert.ToString(timeout));
			AppendAttribute("size", Convert.ToString(size));
		}
		catch (Exception ex)
		{
			Log.Error("Exception logging event: " + ex);
		}
		return base.EventData;
	}
}
