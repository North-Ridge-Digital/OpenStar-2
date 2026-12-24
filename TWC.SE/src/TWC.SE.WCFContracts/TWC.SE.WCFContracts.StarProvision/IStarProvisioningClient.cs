using System.ServiceModel;

namespace TWC.SE.WCFContracts.StarProvision;

[ServiceContract]
public interface IStarProvisioningClient
{
	[OperationContract(IsOneWay = true)]
	void StoreContentBundles(string universe, StarProvisioningResult result);

	[OperationContract(IsOneWay = true)]
	void StoreManagedBundle(string headendId, StarProvisioningResult result);

	[OperationContract(IsOneWay = true)]
	void StoreDataFiles(StarProvisioningResult result);
}
