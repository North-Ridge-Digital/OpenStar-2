using System.ComponentModel;
using TWC.Util.Logging;

namespace TWC.Util.Configuration.Logging;

[Description("Sends log entry as a UDP datagram.")]
public class UdpSendLogHandler : LogHandler
{
	private string hostName;

	private int port = 4092;

	public string serviceName;

	[Description("Host name where datagrams should be sent.")]
	public string HostName
	{
		get
		{
			return hostName;
		}
		set
		{
			hostName = value;
		}
	}

	[Description("Port where datagrams should be sent.")]
	public int Port
	{
		get
		{
			return port;
		}
		set
		{
			port = value;
		}
	}

	[Description("Name of service that will receive UDP Log Messages.")]
	public string ServiceName
	{
		get
		{
			return serviceName;
		}
		set
		{
			serviceName = value;
		}
	}

	public override Log.IHandler Make()
	{
		return Make(new TWC.Util.Logging.UdpSendLogHandler(hostName, port, serviceName));
	}
}
