using System.Xml;
using TWC.I2.MsgEncode;

namespace TWC.I2.MsgProcessor.MsgDecoders
{
	internal class ExecMsgDecodeStep : IMsgDecodeStep
	{

		public ExecMsgDecodeStep(MsgContext msgContext)
		{
			this.msgContext = msgContext;
		}
		private MsgContext msgContext;

		public string Tag => "Exec";

		public string Decode(string payloadFile, XmlElement descriptor)
		{
			string wr = BuildWorkRequest(payloadFile, descriptor);
			msgContext.SendExecutionerWorkRequest(wr);
			return payloadFile;
		}

		private string BuildWorkRequest(string payloadFile, XmlElement descriptor)
		{
			string wr = descriptor.GetAttribute("workRequest");
			return string.Format(wr, payloadFile);
		}
	}
}
