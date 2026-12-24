using System;
using System.Xml;
using TWC.Util.Logging;

namespace TWC.SE.Util.BackChannelEvents;

public class FileTransferEvent : FileEvent
{
	private uint id;

	public FileTransferEvent(string file, bool success, uint id)
		: base("filexfer", file, success)
	{
		this.id = id;
	}

	public override XmlDocument GenerateEventInfo()
	{
		try
		{
			base.GenerateEventInfo();
			AppendAttribute("id", Convert.ToString(id));
		}
		catch (Exception ex)
		{
			Log.Error("Exception logging event: " + ex);
		}
		return base.EventData;
	}
}
