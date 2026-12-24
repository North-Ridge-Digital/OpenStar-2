using System.ServiceModel;

namespace TWC.I2.WCF
{
	[ServiceContract]
	public interface IRenderController
	{
		[OperationContract(IsOneWay = true)]
		void ProcessDoc(string xmlFile);

		[OperationContract]
		bool PlaylistActive(string id);
	}
}
