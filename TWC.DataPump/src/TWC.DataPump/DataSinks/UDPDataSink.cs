using System.Net.Sockets;
using System.Net;

namespace TWC.I2.DataPump.DataSinks
{
	internal class UDPDataSink : IDataSink
	{
		private UdpClient udpClient;

		private IPEndPoint ipEndPoint;

		private readonly IPAddress ipAddr;

		private int udpPort;

		public UDPDataSink(IPAddress addr, int port)
		{
			ipAddr = addr;
			udpPort = port;
			udpClient = new UdpClient();
			ipEndPoint = new IPEndPoint(ipAddr, port);
		}

		public void WriteData(ulong id, byte[] bytes)
		{
		}

		public void Setup()
		{
		}

		public void Teardown()
		{
		}
	}
}
