using System;
using System.Collections;
using System.Text;

namespace TWC.Util;

public class DocBuffer
{
	private ArrayList Docs = new ArrayList();

	private int ByteCount;

	private int CurrPos;

	private int MaxBufferSize;

	public int Length => ByteCount;

	public int MaxSize => MaxBufferSize;

	public DocBuffer(int MaxBufferSize)
	{
		this.MaxBufferSize = MaxBufferSize;
	}

	public bool Append(string s)
	{
		if (s.Length + ByteCount > MaxBufferSize)
		{
			return false;
		}
		ByteCount += s.Length;
		Docs.Add(s);
		return true;
	}

	public int Drain(ref byte[] Output)
	{
		if (Docs.Count == 0)
		{
			return 0;
		}
		int num = Output.Length;
		int num2 = 0;
		while (num > 0)
		{
			num2 = Math.Min(num, ((string)Docs[0]).Length - CurrPos);
			num2 = Encoding.GetEncoding("iso-8859-1").GetBytes((string)Docs[0], CurrPos, num2, Output, Output.Length - num);
			CurrPos += num2;
			ByteCount -= num2;
			num -= num2;
			if (CurrPos == ((string)Docs[0]).Length)
			{
				CurrPos = 0;
				Docs.RemoveAt(0);
			}
			if (Docs.Count == 0)
			{
				break;
			}
		}
		return Output.Length - num;
	}

	public void Clear()
	{
		CurrPos = 0;
		Docs.Clear();
	}
}
