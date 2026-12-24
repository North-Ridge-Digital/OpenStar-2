using System;
using System.Text;

namespace TWC.Util.DataProvider;

public class StringDataProvider : Disposable, IDataProvider, IDisposable
{
	private string s;

	private uint offset;

	public uint Count => (uint)s.Length;

	public uint CountRemaining => (uint)s.Length - offset;

	public StringDataProvider(string s)
	{
		this.s = s;
	}

	public void Start()
	{
		offset = 0u;
	}

	public void GetNextBytes(ref byte[] buf, uint pos, uint count)
	{
		Encoding.GetEncoding("iso-8859-1").GetBytes(s, (int)offset, (int)count, buf, (int)pos);
		offset += count;
	}
}
