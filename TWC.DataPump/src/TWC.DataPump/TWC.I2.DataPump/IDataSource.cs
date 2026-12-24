
namespace TWC.I2.DataPump
{
	public interface IDataSource
	{
		Data ReadData();

		void Setup();

		void Teardown();
	}
}
