using System.ServiceModel;

namespace TWC.I2.WCF
{
	[ServiceContract]
	public interface II2Service
	{
		[OperationContract(IsOneWay = true)]
		void RestartProcess(string name);

		[OperationContract(IsOneWay = true)]
		void RestartProcesses();

		[OperationContract(IsOneWay = true)]
		void ShutdownAndRestartMachine();

		[OperationContract]
		void WriteStatus(string path);

		[OperationContract]
		void InstallUpdates();

		[OperationContract]
		void InstallUpdate(string releaseName);

		[OperationContract(IsOneWay = true)]
		void ReceiveShutdownEvent();
	}
}
