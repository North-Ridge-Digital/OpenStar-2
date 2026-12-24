using System.IO;
using System.Net.Sockets;
using System.Text;
using System.Threading;
using System.Xml;

namespace TWC.Util.Logging;

public class UdpSendLogHandler : AbstractLogHandler
{
	private const int SleepDuration = 300;

	private const uint MaxRetries = 40u;

	private string serviceName;

	private UdpClient udpClient;

	public UdpSendLogHandler(string hostname, int port, string serviceName)
	{
		if (string.IsNullOrEmpty(serviceName))
		{
			this.serviceName = Path.GetFileNameWithoutExtension(SimpleApp.ConfigFile);
		}
		else
		{
			this.serviceName = serviceName;
		}
		udpClient = new UdpClient(hostname, port);
	}

	public override void Write(XmlDocument doc)
	{
		doc.DocumentElement.SetAttribute("service", serviceName);
		byte[] bytes = Encoding.UTF8.GetBytes(doc.DocumentElement.OuterXml);
		uint num = 0u;
		while (true)
		{
			try
			{
				udpClient.Send(bytes, bytes.Length);
				break;
			}
			catch (SocketException ex)
			{
				if (ex.SocketErrorCode != SocketError.WouldBlock || ++num > 40)
				{
					throw;
				}
				Thread.Sleep(300);
			}
		}
	}
}
