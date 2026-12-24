using System.Xml;

namespace TWC.I2.MsgEncode.ProcessingSteps;

public class TransferIdMsgEncodeStep : IMsgEncodeStep
{
	private string id;

	public string Tag => "TransferId";

	public TransferIdMsgEncodeStep(string id)
	{
		this.id = id;
	}

	public string Encode(string payloadFile, XmlElement descriptor)
	{
		XmlElement xmlElement = descriptor.OwnerDocument.CreateElement("Id");
		xmlElement.InnerText = id;
		descriptor.AppendChild(xmlElement);
		return payloadFile;
	}
}
