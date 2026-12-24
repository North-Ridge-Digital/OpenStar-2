using System;
using System.Xml;
using TWC.Util.Logging;

namespace TWC.SE.Util.BackChannelEvents;

public class IdentityChangeEvent : AppEvent
{
	private string name;

	private string oldVal;

	private string newVal;

	public IdentityChangeEvent(string name, string oldVal, string newVal)
		: base("identity-change")
	{
		this.name = name;
		this.oldVal = oldVal;
		this.newVal = newVal;
	}

	public override XmlDocument GenerateEventInfo()
	{
		try
		{
			base.GenerateEventInfo();
			XmlElement xmlElement = base.EventData.CreateElement("change");
			base.EventData.DocumentElement.AppendChild(xmlElement);
			XmlAttribute xmlAttribute = base.EventData.CreateAttribute("name");
			xmlAttribute.Value = name;
			xmlElement.Attributes.Append(xmlAttribute);
			xmlAttribute = base.EventData.CreateAttribute("old-value");
			xmlAttribute.Value = oldVal;
			xmlElement.Attributes.Append(xmlAttribute);
			xmlAttribute = base.EventData.CreateAttribute("new-value");
			xmlAttribute.Value = newVal;
			xmlElement.Attributes.Append(xmlAttribute);
		}
		catch (Exception ex)
		{
			Log.Error("Exception logging event: " + ex);
		}
		return base.EventData;
	}
}
