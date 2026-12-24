using System.ServiceModel;

namespace TWC.ProcessMonitor;

[ServiceContract]
public interface II2Process
{
	[OperationContract]
	bool Ping();

	[OperationContract]
	void SendRefreshCachedCultureInfo();

	[OperationContract]
	void ReceiveRefreshCachedCultureInfo();
}
