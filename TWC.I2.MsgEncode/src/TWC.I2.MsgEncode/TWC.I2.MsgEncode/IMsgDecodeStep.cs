using System.Xml;

namespace TWC.I2.MsgEncode;

public interface IMsgDecodeStep
{
	string Tag { get; }

	string Decode(string payloadFile, XmlElement descriptor);
}
