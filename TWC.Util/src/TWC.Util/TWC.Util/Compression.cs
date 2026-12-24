using System;
using System.IO;
using System.IO.Compression;
using System.Text;

namespace TWC.Util;

public static class Compression
{
	private delegate void CompressionDelegate(MemoryStream ms, byte[] buf, int length);

	public static string DeflateCompress(string text)
	{
		return Compress(text, delegate(MemoryStream ms, byte[] b, int len)
		{
			using DeflateStream deflateStream = new DeflateStream(ms, CompressionMode.Compress, leaveOpen: true);
			deflateStream.Write(b, 0, len);
		});
	}

	public static string DeflateUncompress(string text)
	{
		return Decompress(text, delegate(MemoryStream ms, byte[] b, int len)
		{
			using DeflateStream deflateStream = new DeflateStream(ms, CompressionMode.Decompress, leaveOpen: true);
			deflateStream.Read(b, 0, len);
		});
	}

	public static string GZipCompress(string text)
	{
		return Compress(text, delegate(MemoryStream ms, byte[] b, int len)
		{
			using GZipStream gZipStream = new GZipStream(ms, CompressionMode.Compress, leaveOpen: true);
			gZipStream.Write(b, 0, len);
		});
	}

	public static string GZipUncompress(string text)
	{
		return Decompress(text, delegate(MemoryStream ms, byte[] b, int len)
		{
			using GZipStream gZipStream = new GZipStream(ms, CompressionMode.Decompress, leaveOpen: true);
			gZipStream.Read(b, 0, len);
		});
	}

	private static string Compress(string text, CompressionDelegate dlg)
	{
		byte[] bytes = Encoding.UTF8.GetBytes(text);
		using MemoryStream memoryStream = new MemoryStream();
		dlg(memoryStream, bytes, bytes.Length);
		memoryStream.Position = 0L;
		byte[] array = new byte[memoryStream.Length];
		memoryStream.Read(array, 0, array.Length);
		byte[] array2 = new byte[array.Length + 4];
		Buffer.BlockCopy(array, 0, array2, 4, array.Length);
		Buffer.BlockCopy(BitConverter.GetBytes(bytes.Length), 0, array2, 0, 4);
		return Convert.ToBase64String(array2);
	}

	private static string Decompress(string compressedText, CompressionDelegate dlg)
	{
		byte[] array = Convert.FromBase64String(compressedText);
		using MemoryStream memoryStream = new MemoryStream();
		int num = BitConverter.ToInt32(array, 0);
		memoryStream.Write(array, 4, array.Length - 4);
		byte[] array2 = new byte[num];
		memoryStream.Position = 0L;
		dlg(memoryStream, array2, array2.Length);
		return Encoding.UTF8.GetString(array2);
	}
}
