using System.ServiceModel;

namespace TWC.I2.WCF
{
	[ServiceContract]
	public interface IMsgProcessor
	{
		[OperationContract(IsOneWay = true)]
		void ProcessMsg(string msgFile);

		[OperationContract(IsOneWay = true)]
		void ProcessHighPriorityMsg(string msgFile);
	}
}
