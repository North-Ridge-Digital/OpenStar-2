using System.Collections.Generic;
using System.IO;
using System.Xml;

namespace TWC.I2.MsgEncode;

public sealed class MsgEncoder
{
	private readonly List<IMsgEncodeStep> encodeChain;

	public MsgEncoder(IMsgEncodeStep step)
	{
		encodeChain = new List<IMsgEncodeStep> { step };
	}

	public MsgEncoder(IEnumerable<IMsgEncodeStep> encChain)
	{
		encodeChain = new List<IMsgEncodeStep>(encChain);
	}

	public void Encode(string payloadFile)
	{
		XmlDocument xmlDocument = new XmlDocument();
		XmlElement xmlElement = xmlDocument.CreateElement("Msg");
		xmlDocument.AppendChild(xmlElement);
		foreach (IMsgEncodeStep item in encodeChain)
		{
			XmlElement xmlElement2 = xmlDocument.CreateElement(item.Tag);
			xmlElement.AppendChild(xmlElement2);
			string text = item.Encode(payloadFile, xmlElement2);
			if (payloadFile != text)
			{
				File.Delete(payloadFile);
				File.Move(text, payloadFile);
			}
		}
		FormatMsgFile(payloadFile, xmlDocument);
	}

	private static void FormatMsgFile(string fname, XmlDocument descriptorDoc)
	{
		string innerXml = descriptorDoc.InnerXml;
		using BinaryWriter binaryWriter = new BinaryWriter(File.Open(fname, FileMode.Append, FileAccess.Write));
		binaryWriter.Write(innerXml.ToCharArray());
		binaryWriter.Write(Common.Magic.ToCharArray());
		binaryWriter.Write((uint)innerXml.Length);
	}
}
