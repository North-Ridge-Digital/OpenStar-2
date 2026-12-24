using System.IO;
using System.Xml;
using System;
using TWC.I2.MsgEncode;
using TWC.I2.Util;
using TWC.Util;

namespace TWC.I2.MsgProcessor.MsgDecoders
{
	public class TransferIdMsgDecodeStep : IMsgDecodeStep
	{

		public TransferIdMsgDecodeStep(MsgContext msgContext)
		{
			this.msgContext = msgContext;
		}

		public string Decode(string payloadFile, XmlElement descriptor)
		{
			LogTransferId(descriptor.SelectSingleNode("Id"), msgContext);
			return payloadFile;
		}
		private MsgContext msgContext;

		private static readonly string lockMe = "fooBar";

		public string Tag => "TransferId";

		private static void LogTransferId(XmlNode id, MsgContext msgContext)
		{
			lock (lockMe)
			{
				DateTime now = DateTime.UtcNow;
				string fileName = string.Format("{0}_{1}.xml", msgContext.MachineConfig.GetHeadendId(), now.ToString("yyyyMMdd"));
				string filePath = Path.Combine(Config.LogRoot, fileName);
				StreamWriter sw = new StreamWriter(new FileStream(filePath, FileMode.Append, FileAccess.Write, FileShare.Read));
				NoNamespaceXmlWriter writer = new NoNamespaceXmlWriter(sw);
				id.WriteTo(writer);
				writer.WriteRaw("\n");
				writer.Close();
			}
		}
	}
}
