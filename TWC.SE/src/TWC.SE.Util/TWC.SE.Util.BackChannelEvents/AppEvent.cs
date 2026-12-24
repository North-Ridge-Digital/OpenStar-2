using System;
using System.Xml;

namespace TWC.SE.Util.BackChannelEvents;

public abstract class AppEvent : IAppEvent
{
	private DateTime now;

	private XmlDocument eventData;

	private string type;

	public DateTime Now
	{
		get
		{
			return now;
		}
		set
		{
			now = value;
		}
	}

	public XmlDocument EventData
	{
		get
		{
			return eventData;
		}
		set
		{
			eventData = value;
		}
	}

	public AppEvent(string type)
	{
		this.type = type;
	}

	public virtual XmlDocument GenerateEventInfo()
	{
		now = DateTime.UtcNow;
		eventData = new XmlDocument();
		XmlElement newChild = eventData.CreateElement(type);
		eventData.AppendChild(newChild);
		AppendAttribute("date", Now.Date.ToString("MM/dd/yyyy"));
		AppendAttribute("time", Now.ToString("hh:mm:ss:fff tt"));
		return EventData;
	}

	public virtual void AppendAttribute(string name, string value)
	{
		if (!string.IsNullOrEmpty(name) && !string.IsNullOrEmpty(value))
		{
			XmlAttribute xmlAttribute = eventData.CreateAttribute(name);
			xmlAttribute.Value = value;
			EventData.DocumentElement.Attributes.Append(xmlAttribute);
		}
	}
}
