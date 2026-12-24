using System.ServiceModel;
using TWC.Util.DataContracts;

namespace TWC.Util.Communication;

[ServiceContract(Namespace = "http://TheWeatherChannel/Services/")]
public interface ClientProvisioning
{
	[OperationContract]
	ProvisioningInfo GetProvisioningInfoCollection(int clientId);
}
