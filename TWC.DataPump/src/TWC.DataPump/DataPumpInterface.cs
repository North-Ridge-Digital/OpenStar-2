
namespace TWC.I2.DataPump
{
	public class Data
	{
		public readonly byte[] Bytes;

		public readonly ulong Id;

		public Data(ulong id, byte[] bytes)
		{
			Id = id;
			Bytes = bytes;
		}
	}
}
