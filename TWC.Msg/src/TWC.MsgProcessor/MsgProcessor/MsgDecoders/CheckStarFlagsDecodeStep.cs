using System.Xml;
using TWC.I2.MsgEncode;

namespace TWC.I2.MsgProcessor.MsgDecoders
{
	public class CheckStarFlagsDecodeStep : IMsgDecodeStep
	{

		public CheckStarFlagsDecodeStep(MsgContext msgContext)
		{
			this.msgContext = msgContext;
		}
		private MsgContext msgContext;

		public string Tag => "CheckStarFlags";

		public string Decode(string payloadFile, XmlElement descriptor)
		{
			bool success = false;
			foreach (XmlElement e in descriptor.SelectNodes("Flag"))
			{
				if (msgContext.MachineConfig.HasFlag(e.InnerText))
				{
					success = true;
					break;
				}
			}
			if (!success)
			{
				return null;
			}
			return payloadFile;
		}
	}
}
