using System.Runtime.Serialization;

namespace TWC.SE.WCFContracts.StarProvision;

[DataContract]
public class StarProvisioningResult
{
	[DataMember]
	public bool Succeeded { get; set; }

	[DataMember]
	public string Message { get; set; }

	[DataMember]
	public string[] Files { get; set; }
}
