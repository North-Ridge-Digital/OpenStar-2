using System.Runtime.Serialization;
using System.ServiceModel;
using System.ServiceModel.Channels;

namespace TWC.SE.WCFContracts.StarProvision;

[DataContract]
public class ConnectionInfo
{
	[DataMember]
	public string Host { get; set; }

	[DataMember]
	public int Port { get; set; }

	[DataMember]
	public string Service { get; set; }

	[DataMember]
	public ConnectionType ConnectionType { get; set; }

	public Binding GetBinding()
	{
		return ConnectionType switch
		{
			ConnectionType.Http => new BasicHttpBinding(), 
			ConnectionType.NetTcp => new NetTcpBinding(SecurityMode.None, reliableSessionEnabled: false), 
			_ => null, 
		};
	}

	public override string ToString()
	{
		string text = ((ConnectionType == ConnectionType.Http) ? "http://" : "net.tcp://");
		return text + Host + ":" + Port + "/" + Service;
	}
}
