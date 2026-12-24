using TWC.I2.WCF;

namespace TWC.I2.MsgProcessor.WCF
{
	public class MsgProcessorWCFService : IMsgProcessor
	{
		public void ProcessMsg(string msgFile)
		{
			MsgProcessorApp.Instance.Process(msgFile, highPriority: false);
		}

		public void ProcessHighPriorityMsg(string msgFile)
		{
			MsgProcessorApp.Instance.Process(msgFile, highPriority: true);
		}
	}
}
