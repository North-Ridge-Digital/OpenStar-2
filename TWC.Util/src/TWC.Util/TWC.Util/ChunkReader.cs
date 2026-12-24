using System.Collections;
using System.Text;

namespace TWC.Util;

public class ChunkReader
{
	public delegate void ChunkProcessor(string s);

	private bool keepSeparator;

	private string separator;

	private ArrayList chunks = new ArrayList(1024);

	private string prevTail = string.Empty;

	public event ChunkProcessor ChunkReceived;

	public ChunkReader(string separator, bool keepSeparator)
	{
		this.separator = separator;
		this.keepSeparator = keepSeparator;
	}

	public void Ingest(ref byte[] bytes, int nbytes)
	{
		string text = Encoding.GetEncoding("iso-8859-1").GetString(bytes, 0, nbytes);
		int num = 0;
		string text2 = ((prevTail.Length <= 0) ? text : (prevTail + text));
		int num2 = text2.IndexOf(separator);
		if (num2 >= 0)
		{
			string text3;
			if (chunks.Count > 0)
			{
				chunks.Add(text);
				text3 = string.Concat(chunks.ToArray());
				num2 = text3.Length - text2.Length + num2;
				chunks.Clear();
			}
			else
			{
				text3 = text;
			}
			while (num2 > -1)
			{
				int num3 = num2 + separator.Length;
				int length = (keepSeparator ? num3 : num2) - num;
				string s = text3.Substring(num, length);
				num = num3;
				num2 = ((num3 == text3.Length) ? (-1) : text3.IndexOf(separator, num3));
				this.ChunkReceived(s);
			}
			if (num < text3.Length)
			{
				int num4 = text3.Length - num;
				chunks.Add(text3.Substring(num, num4));
				num4 = ((num4 < separator.Length - 1) ? num4 : (separator.Length - 1));
				prevTail = text3.Substring(text3.Length - num4, num4);
			}
			else
			{
				prevTail = string.Empty;
			}
			return;
		}
		chunks.Add(text);
		if (text.Length >= separator.Length - 1)
		{
			prevTail = text.Substring(text.Length - (separator.Length - 1));
			return;
		}
		prevTail += text;
		if (prevTail.Length >= separator.Length - 1)
		{
			prevTail = prevTail.Substring(prevTail.Length - (separator.Length - 1));
		}
	}

	public void Ingest(ref byte[] bytes)
	{
		Ingest(ref bytes, bytes.Length);
	}
}
