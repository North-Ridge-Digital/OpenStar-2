using System;
using System.Xml;
using TWC.Util.Logging;

namespace TWC.SE.Util.BackChannelEvents;

public abstract class FileEvent : AppEvent
{
	private string file;

	private bool success;

	public FileEvent(string type, string file, bool success)
		: base(type)
	{
		this.file = file;
		this.success = success;
	}

	public override XmlDocument GenerateEventInfo()
	{
		try
		{
			base.GenerateEventInfo();
			AppendAttribute("file", file);
			AppendAttribute("success", Convert.ToString(success));
		}
		catch (Exception ex)
		{
			Log.Error("Exception logging event: " + ex);
		}
		return base.EventData;
	}
}
