using System.Collections.Generic;
using System.Xml;

namespace TWC.I2.MsgEncode.ProcessingSteps;

public class CheckHeadendIdMsgEncodeStep : IMsgEncodeStep
{
	private IEnumerable<string> ids;

	public string Tag => "CheckHeadendId";

	public CheckHeadendIdMsgEncodeStep(IEnumerable<string> ids)
	{
		this.ids = ids;
	}

	public CheckHeadendIdMsgEncodeStep(string id)
	{
		ids = new string[1] { id };
	}

	public string Encode(string payloadFile, XmlElement descriptor)
	{
		foreach (string id in ids)
		{
			XmlElement xmlElement = descriptor.OwnerDocument.CreateElement("HeadendId");
			xmlElement.InnerText = id;
			descriptor.AppendChild(xmlElement);
		}
		return payloadFile;
	}
}
