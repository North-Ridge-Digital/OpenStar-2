using System.ServiceModel;

namespace TWC.I2.WCF
{
	[ServiceContract]
	public interface IDataPump
	{
		[OperationContract(IsOneWay = true)]
		void EnqueueFile(string fileName, ulong id);

		[OperationContract(IsOneWay = true)]
		void DequeueFile(string fileName);
	}
}
