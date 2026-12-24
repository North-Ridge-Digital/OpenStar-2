using System;
using System.Collections;
using System.Collections.Generic;
using TWC.Util;

namespace TWC.Msg;

public abstract class Msg : Disposable, IEnumerable<byte[]>, IEnumerable
{
	private byte[] tempBuff;

	public abstract uint MaxPacketSize { get; }

	public Msg()
	{
		tempBuff = new byte[MaxPacketSize];
	}

	public abstract uint CalcMsgXmitSize();

	public abstract uint CalcMsgPacketCount();

	public abstract void Start();

	public abstract uint GetNextPacket(ref byte[] buf, uint offset);

	public byte[] GetNextPacket()
	{
		uint nextPacket = GetNextPacket(ref tempBuff, 0u);
		if (nextPacket == 0)
		{
			return null;
		}
		byte[] array = new byte[nextPacket];
		Array.Copy(tempBuff, array, nextPacket);
		return array;
	}

	public IEnumerator<byte[]> GetEnumerator()
	{
		Start();
		for (byte[] res = GetNextPacket(); res != null; res = GetNextPacket())
		{
			yield return res;
		}
	}

	IEnumerator IEnumerable.GetEnumerator()
	{
		return null;
	}
}
