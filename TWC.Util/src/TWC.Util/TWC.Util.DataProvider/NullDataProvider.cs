using System;

namespace TWC.Util.DataProvider;

public class NullDataProvider : Disposable, IDataProvider, IDisposable
{
	public uint Count => 0u;

	public uint CountRemaining => 0u;

	public void Start()
	{
	}

	public void GetNextBytes(ref byte[] buf, uint pos, uint count)
	{
	}
}
