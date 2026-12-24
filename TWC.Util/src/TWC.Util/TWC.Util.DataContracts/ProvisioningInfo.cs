using System.Runtime.Serialization;

namespace TWC.Util.DataContracts;

[DataContract(Namespace = "http://TheWeatherChannel/Services/Data", Name = "ProvisioningInfo")]
public class ProvisioningInfo
{
	private ProvisionFileInfoCollection _files = new ProvisionFileInfoCollection();

	[DataMember]
	public ProvisionFileInfoCollection Files
	{
		get
		{
			return _files;
		}
		set
		{
			_files = value;
		}
	}
}
