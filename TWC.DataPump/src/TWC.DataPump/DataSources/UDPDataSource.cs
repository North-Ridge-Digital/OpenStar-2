using System.Net.Sockets;
using System.Net;

namespace TWC.I2.DataPump.DataSources
{
	internal class UDPDataSource : IDataSource
	{
		private UdpClient udpClient;

		private IPEndPoint ipEndPoint;

		private IPAddress ipAddr;

		private int udpPort;

		public UDPDataSource(IPAddress addr, int port)
		{
			ipAddr = addr;
			udpPort = port;
			udpClient = new UdpClient();
			ipEndPoint = new IPEndPoint(ipAddr, port);
		}

		~UDPDataSource()
		{
			udpClient.Close();
		}

		public Data ReadData()
		{
			byte[] bytes = udpClient.Receive(ref ipEndPoint);
			return new Data(0uL, bytes);
		}

		public void Setup()
		{
		}

		public void Teardown()
		{
		}
	}
}
