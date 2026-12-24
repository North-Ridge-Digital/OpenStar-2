using System;
using System.IO;
using System.Net;

namespace TWC.Util.DataProvider;

public class StreamDataProvider : Disposable, IDataProvider, IDisposable
{
	private Stream stream;

	private long offset;

	private long length;

	public uint Count => (uint)(length - offset);

	public uint CountRemaining => (uint)(offset + length - stream.Position);

	public StreamDataProvider(Stream stream)
		: this(stream, 0L, stream.Length)
	{
	}

	public StreamDataProvider(Stream stream, long offset)
		: this(stream, offset, stream.Length - offset)
	{
	}

	public StreamDataProvider(Stream stream, long offset, long length)
	{
		this.stream = stream;
		this.offset = offset;
		this.length = length;
	}

	public static StreamDataProvider MakeFromUri(string uri)
	{
		WebClient webClient = new WebClient();
		return new StreamDataProvider(webClient.OpenRead(uri));
	}

	public void Start()
	{
		stream.Position = offset;
	}

	public void GetNextBytes(ref byte[] buf, uint pos, uint count)
	{
		int num;
		for (int i = stream.Read(buf, (int)pos, (int)count); i < count; i += num)
		{
			num = stream.Read(buf, (int)(pos + i), (int)(count - i));
		}
	}

	protected override void DisposeManaged()
	{
		if (stream != null)
		{
			stream.Close();
			stream = null;
		}
	}
}
