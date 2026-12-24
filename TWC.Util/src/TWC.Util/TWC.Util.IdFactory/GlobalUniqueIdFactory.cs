using System.IO;
using System.Threading;

namespace TWC.Util.IdFactory;

public class GlobalUniqueIdFactory : DisposableIdFactoryBase
{
	private uint step;

	private string fileName;

	private uint current;

	private uint myMaxValue;

	[DisposableItem]
	private Mutex mutex;

	public GlobalUniqueIdFactory(string dir, string idName, uint step)
	{
		this.step = step;
		fileName = $"{dir}\\{idName}.id";
		current = 0u;
		myMaxValue = 0u;
		mutex = new Mutex(initiallyOwned: false, idName);
		GetNextRange();
		SetDetails("GlobalUniqueIdFactory({0}, {1}, {2})", step, dir, idName);
	}

	public override uint GetNext()
	{
		if (current >= myMaxValue)
		{
			GetNextRange();
		}
		return ++current;
	}

	private void GetNextRange()
	{
		FileStream fileStream = null;
		bool flag = false;
		try
		{
			flag = mutex.WaitOne();
			fileStream = new FileStream(fileName, FileMode.OpenOrCreate, FileAccess.ReadWrite);
			uint num = 0u;
			if (fileStream.Length > 0)
			{
				BinaryReader binaryReader = new BinaryReader(fileStream);
				num = binaryReader.ReadUInt32();
			}
			if ((uint)(-1 - (int)step) > num)
			{
				current = num;
				myMaxValue = current + step;
			}
			else
			{
				current = 0u;
				myMaxValue = current + step;
			}
			fileStream.Seek(0L, SeekOrigin.Begin);
			BinaryWriter binaryWriter = new BinaryWriter(fileStream);
			binaryWriter.Write(myMaxValue);
		}
		finally
		{
			fileStream?.Close();
			if (flag)
			{
				mutex.ReleaseMutex();
			}
		}
	}
}
