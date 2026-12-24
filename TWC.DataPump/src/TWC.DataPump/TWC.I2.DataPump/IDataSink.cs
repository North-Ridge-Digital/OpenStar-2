
namespace TWC.I2.DataPump
{
	public interface IDataSink
	{
		void WriteData(ulong id, byte[] bytes);

		void Setup();

		void Teardown();
	}
}
