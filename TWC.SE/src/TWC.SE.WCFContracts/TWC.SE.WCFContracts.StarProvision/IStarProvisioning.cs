using System.ServiceModel;

namespace TWC.SE.WCFContracts.StarProvision;

[ServiceContract]
public interface IStarProvisioning
{
	[OperationContract(IsOneWay = true)]
	void GetContentBundle(string universe, ConnectionInfo connectionInfo);

	[OperationContract(IsOneWay = true)]
	void GetManagedBundleByHeadend(string headendId, ConnectionInfo connectionInfo);

	[OperationContract(IsOneWay = true)]
	void GetManagedBundleByUniverse(string universe, ConnectionInfo connectionInfo);

	[OperationContract(IsOneWay = true)]
	void GetDataFiles(string universe, ConnectionInfo connectionInfo);

	[OperationContract]
	string GetHeadendId(string headendId);
}
