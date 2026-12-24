using TWC.I2.Common;
using TWC.Tsii;

namespace TWC.I2.DataPump.DataSinks
{
	internal class T2DataSink : IDataSink
	{
		private OfflineDecoder decoder;

		public void Setup()
		{
			decoder = new OfflineDecoder(new SafeBoard(Permissions.Status), Permissions.Control);
		}

		public void Teardown()
		{
			decoder.Dispose();
			decoder = null;
		}

		public void WriteData(ulong id, byte[] data)
		{
			decoder.Write(data);
		}
	}
}
