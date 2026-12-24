using System;
using System.Diagnostics;
using System.IO;

namespace TWC.I2.MsgEncode.FEC.Decoder;

internal class Version1 : FecDecoder
{
	private byte gridWidth;

	private byte minGridWidth;

	private byte maxGridWidth;

	public Version1(Stream inputStream, ushort packetSize, uint filesize, byte minGridWidth, byte maxGridWidth)
		: base(inputStream, packetSize, filesize)
	{
		gridWidth = 0;
		this.minGridWidth = minGridWidth;
		this.maxGridWidth = maxGridWidth;
		AllocateBuffers(Math.Max(maxGridWidth * maxGridWidth + 2 * maxGridWidth, 3));
	}

	public override bool Decode(Stream outputStream)
	{
		outputStream.SetLength(0L);
		uint num = base.Filesize;
		uint num2 = (num + base.DataSize - 1) / base.DataSize;
		uint num3 = num2;
		base.PacketsRead = 0u;
		while (num3 != 0)
		{
			bool flag = false;
			gridWidth = 0;
			byte b = maxGridWidth;
			while (!flag && b >= minGridWidth)
			{
				uint num4 = (uint)(b * b);
				uint num5 = (uint)(2 * b);
				uint num6 = num4 + num5;
				if (num3 > num4)
				{
					ReadPackets(base.InputStream, num6, base.DataSize * num6);
					gridWidth = b;
					num -= base.DataSize * num4;
					num3 -= num4;
					flag = true;
				}
				else if (num3 == num4)
				{
					ReadPackets(base.InputStream, num6, num + base.DataSize * num5);
					gridWidth = b;
					num = 0u;
					num3 = 0u;
					flag = true;
				}
				b--;
			}
			if (!flag)
			{
				switch (num3)
				{
				case 2u:
					ReadPackets(base.InputStream, 3u, num + base.DataSize);
					num = 0u;
					num3 = 0u;
					flag = true;
					break;
				case 1u:
					ReadPackets(base.InputStream, 2u, num + base.DataSize);
					num = 0u;
					num3 = 0u;
					flag = true;
					break;
				default:
					ReadPackets(base.InputStream, 3u, (uint)(base.DataSize * 3));
					num -= (uint)(base.DataSize * 2);
					num3 -= 2;
					flag = true;
					break;
				}
			}
			if (!flag || !AttemptDecode(outputStream))
			{
				return false;
			}
		}
		return true;
	}

	private bool AttemptDecode(Stream outputStream)
	{
		if (decodebuffercount == 2)
		{
			if (validbuffers[0])
			{
				outputStream.Write(buffers[0], 0, buffersize[1]);
				return true;
			}
			if (validbuffers[1])
			{
				outputStream.Write(buffers[1], 0, buffersize[1]);
				return true;
			}
		}
		else if (decodebuffercount == 3)
		{
			if (validbuffercount >= 2)
			{
				if (!validbuffers[0])
				{
					XOrBuffer(0, 1);
					XOrBuffer(0, 2);
				}
				outputStream.Write(buffers[0], 0, buffersize[0]);
				if (!validbuffers[2])
				{
					XOrBuffer(2, 0);
					XOrBuffer(2, 1);
				}
				outputStream.Write(buffers[2], 0, buffersize[2]);
				return true;
			}
		}
		else
		{
			bool flag = true;
			for (int i = 2 * gridWidth; i < decodebuffercount; i++)
			{
				if (!validbuffers[i])
				{
					flag = false;
				}
			}
			if (!flag)
			{
				bool flag2;
				do
				{
					flag2 = false;
					for (int j = 0; j < gridWidth; j++)
					{
						flag2 |= MakeValidGridRow(j);
						flag2 |= MakeValidGridColumn(j);
					}
				}
				while (flag2);
			}
			flag = true;
			for (int k = 2 * gridWidth; k < decodebuffercount; k++)
			{
				if (!validbuffers[k])
				{
					flag = false;
				}
			}
			if (flag)
			{
				for (int l = 2 * gridWidth; l < decodebuffercount; l++)
				{
					outputStream.Write(buffers[l], 0, buffersize[l]);
				}
				return true;
			}
		}
		return false;
	}

	private bool MakeValidGridRow(int row)
	{
		int num = -1;
		if (!validbuffers[row])
		{
			num = row;
		}
		for (int i = 0; i < gridWidth; i++)
		{
			int playloadBufferIndex = GetPlayloadBufferIndex(i, row);
			if (!validbuffers[playloadBufferIndex])
			{
				if (num != -1)
				{
					return false;
				}
				num = playloadBufferIndex;
			}
		}
		if (num == -1)
		{
			return false;
		}
		XOrBuffer(num, row);
		for (int j = 0; j < gridWidth; j++)
		{
			int playloadBufferIndex2 = GetPlayloadBufferIndex(j, row);
			if (num != playloadBufferIndex2)
			{
				XOrBuffer(num, playloadBufferIndex2);
			}
		}
		validbuffers[num] = true;
		validbuffercount++;
		return true;
	}

	private bool MakeValidGridColumn(int col)
	{
		int num = -1;
		if (!validbuffers[gridWidth + col])
		{
			num = gridWidth + col;
		}
		for (int i = 0; i < gridWidth; i++)
		{
			int playloadBufferIndex = GetPlayloadBufferIndex(col, i);
			if (!validbuffers[playloadBufferIndex])
			{
				if (num != -1)
				{
					return false;
				}
				num = playloadBufferIndex;
			}
		}
		if (num == -1)
		{
			return false;
		}
		XOrBuffer(num, gridWidth + col);
		for (int j = 0; j < gridWidth; j++)
		{
			int playloadBufferIndex2 = GetPlayloadBufferIndex(col, j);
			if (num != playloadBufferIndex2)
			{
				XOrBuffer(num, playloadBufferIndex2);
			}
		}
		validbuffers[num] = true;
		validbuffercount++;
		return true;
	}

	private void DumpLine(int blocks)
	{
		for (int i = 0; i < blocks; i++)
		{
		}
	}

	private void DumpPackets()
	{
		DumpLine(gridWidth + 1);
		for (int i = 0; i < gridWidth; i++)
		{
			for (int j = 0; j < gridWidth; j++)
			{
				GetPlayloadBufferIndex(j, i);
			}
			DumpLine(gridWidth + 1);
		}
		for (int k = 0; k < gridWidth; k++)
		{
		}
		DumpLine(gridWidth);
	}

	private void FecBuffer(int b1, int b2, int p1)
	{
		XOrBuffer(p1, b1);
		XOrBuffer(p1, b2);
	}

	private void FecRow(int row)
	{
		for (int i = 0; i < gridWidth; i++)
		{
			int playloadBufferIndex = GetPlayloadBufferIndex(i, row);
			XOrBuffer(row, playloadBufferIndex);
		}
	}

	private void FecColumn(int col)
	{
		for (int i = 0; i < gridWidth; i++)
		{
			int playloadBufferIndex = GetPlayloadBufferIndex(col, i);
			XOrBuffer(gridWidth + i, playloadBufferIndex);
		}
	}

	private int GetPlayloadBufferIndex(int col, int row)
	{
		return gridWidth * 2 + row * gridWidth + col;
	}

	[Conditional("DEBUG")]
	private void DebugMessage(string msg)
	{
		StackFrame stackFrame = new StackFrame(1, fNeedFileInfo: true);
		stackFrame.GetFileName();
		stackFrame.GetFileLineNumber();
	}
}
