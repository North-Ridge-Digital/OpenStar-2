using System.ServiceModel;

namespace TWC.I2.WCF
{
	[ServiceContract]
	public interface II2Service
	{
		[OperationContract(IsOneWay = true)]
		void ReceiveShutdownEvent();
	}
}
