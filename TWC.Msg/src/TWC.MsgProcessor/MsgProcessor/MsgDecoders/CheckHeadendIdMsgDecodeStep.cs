using System.Xml;
using TWC.I2.MsgEncode;

namespace TWC.I2.MsgProcessor.MsgDecoders
{
	public class CheckHeadendIdMsgDecodeStep : IMsgDecodeStep
	{

		public CheckHeadendIdMsgDecodeStep(MsgContext msgContext)
		{
			this.msgContext = msgContext;
		}
		private MsgContext msgContext;

		public string Tag => "CheckHeadendId";

		public string Decode(string payloadFile, XmlElement descriptor)
		{
			string hid = msgContext.MachineConfig.GetHeadendId();
			bool match = false;
			foreach (XmlElement e in descriptor.SelectNodes("HeadendId"))
			{
				if (e.InnerText == hid)
				{
					match = true;
					break;
				}
			}
			if (!match)
			{
				return null;
			}
			return payloadFile;
		}
	}
}
