using System.Runtime.Serialization;

namespace TWC.Util.DataContracts;

[DataContract(Namespace = "http://TheWeatherChannel/Services/Data", Name = "ProvisionFileInfo")]
public class ProvisionFileInfo
{
	private string _source;

	private string _destination;

	[DataMember]
	public string Source
	{
		get
		{
			return _source;
		}
		set
		{
			_source = value;
		}
	}

	[DataMember]
	public string Destination
	{
		get
		{
			return _destination;
		}
		set
		{
			_destination = value;
		}
	}
}
