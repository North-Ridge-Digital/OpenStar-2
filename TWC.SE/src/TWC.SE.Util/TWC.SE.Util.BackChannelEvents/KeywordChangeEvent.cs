using System;
using System.Collections.Generic;
using System.Xml;
using TWC.Util.Logging;

namespace TWC.SE.Util.BackChannelEvents;

public class KeywordChangeEvent : AppEvent
{
	private List<string> oldKeywords;

	private List<string> newKeywords;

	public KeywordChangeEvent(List<string> oldKeywords, List<string> newKeywords)
		: base("keyword-change")
	{
		this.oldKeywords = oldKeywords;
		this.newKeywords = newKeywords;
	}

	public override XmlDocument GenerateEventInfo()
	{
		try
		{
			base.GenerateEventInfo();
			foreach (string oldKeyword in oldKeywords)
			{
				GenNode(oldKeyword, "old");
			}
			foreach (string newKeyword in newKeywords)
			{
				GenNode(newKeyword, "new");
			}
		}
		catch (Exception ex)
		{
			Log.Error("Exception logging event: " + ex);
		}
		return base.EventData;
	}

	private void GenNode(string kw, string type)
	{
		XmlElement xmlElement = base.EventData.CreateElement(type);
		XmlElement xmlElement2 = base.EventData.CreateElement("keyword");
		XmlAttribute xmlAttribute = base.EventData.CreateAttribute("name");
		xmlAttribute.Value = kw;
		xmlElement2.Attributes.Append(xmlAttribute);
		xmlElement.AppendChild(xmlElement2);
		base.EventData.DocumentElement.AppendChild(xmlElement);
	}
}
