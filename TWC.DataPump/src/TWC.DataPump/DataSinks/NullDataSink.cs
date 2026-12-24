
namespace TWC.I2.DataPump.DataSinks
{
	internal class NullDataSink : IDataSink
	{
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
