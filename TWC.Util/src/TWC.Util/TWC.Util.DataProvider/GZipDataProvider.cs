using System;
using System.IO;
using System.IO.Compression;
using System.Net;

namespace TWC.Util.DataProvider;

public class GZipDataProvider : Disposable, IDataProvider, IDisposable
{
	private StreamDataProvider dataStream;

	private string fileName;

	public uint Count => dataStream.Count;

	public uint CountRemaining => dataStream.CountRemaining;

	public GZipDataProvider(Stream stream)
	{
		CompressStream(stream);
	}

	public static GZipDataProvider MakeFromUri(string uri)
	{
		WebClient webClient = new WebClient();
		return new GZipDataProvider(webClient.OpenRead(uri));
	}

	private void CompressStream(Stream stream)
	{
		fileName = Toolbox.GetTempFileName("GZIPFile");
		FileStream stream2 = new FileStream(fileName, FileMode.Create, FileAccess.ReadWrite);
		GZipStream writeStream = new GZipStream(stream2, CompressionMode.Compress);
		Toolbox.CopyStream(stream, writeStream);
		dataStream = new StreamDataProvider(stream2);
	}

	public void Start()
	{
		dataStream.Start();
	}

	public void GetNextBytes(ref byte[] buf, uint pos, uint count)
	{
		dataStream.GetNextBytes(ref buf, pos, count);
	}

	protected override void DisposeManaged()
	{
		if (dataStream != null)
		{
			File.Delete(fileName);
			dataStream.Dispose();
		}
	}
}
