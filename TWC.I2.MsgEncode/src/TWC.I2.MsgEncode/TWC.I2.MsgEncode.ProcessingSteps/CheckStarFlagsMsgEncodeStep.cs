using System.Collections.Generic;
using System.Xml;

namespace TWC.I2.MsgEncode.ProcessingSteps;

public class CheckStarFlagsMsgEncodeStep : IMsgEncodeStep
{
	private const string TAG = "CheckStarFlags";

	private IEnumerable<string> flags;

	public string Tag => "CheckStarFlags";

	public CheckStarFlagsMsgEncodeStep(IEnumerable<string> flags)
	{
		this.flags = flags;
	}

	public CheckStarFlagsMsgEncodeStep(string flag)
	{
		flags = new string[1] { flag };
	}

	public string Encode(string payloadFile, XmlElement descriptor)
	{
		foreach (string flag in flags)
		{
			XmlElement xmlElement = descriptor.OwnerDocument.CreateElement("Flag");
			xmlElement.InnerText = flag;
			descriptor.AppendChild(xmlElement);
		}
		return payloadFile;
	}
}
