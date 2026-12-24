using System.ServiceModel;

namespace TWC.I2.WCF
{
	[ServiceContract]
	public interface IExecutioner
	{
		[OperationContract]
		void ExecuteAsync(string workRequest);

		[OperationContract]
		void Execute(string workRequest);
	}
}
