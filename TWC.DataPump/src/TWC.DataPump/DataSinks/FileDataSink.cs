using System.IO;
using System;

namespace TWC.I2.DataPump.DataSinks
{
	internal class FileDataSink : IDataSink, IDisposable
	{
		private readonly FileStream fs;

		public FileDataSink(string fileName)
		{
			fs = new FileStream(fileName, FileMode.OpenOrCreate);
		}

		public void WriteData(ulong id, byte[] data)
		{
			fs.Write(data, 0, data.Length);
		}

		public void Dispose()
		{
			fs.Close();
		}

		public void Setup()
		{
		}

		public void Teardown()
		{
		}
	}
}
