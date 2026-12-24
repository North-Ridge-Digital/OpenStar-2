using System.IO;

namespace TWC.I2.MsgEncode.FEC.Encoder;

internal class Version1 : FecEncoder
{
	protected override int BufferCount => base.MaxGridWidth * base.MaxGridWidth + 2 * base.MaxGridWidth;

	public Version1(ushort packetSize, byte minGridWidth, byte maxGridWidth)
		: base(FecEncoding.Version1, packetSize, minGridWidth, maxGridWidth)
	{
	}

	protected override uint InternalEncode(Stream inputStream, Stream outputStream)
	{
		inputStream.Seek(0L, SeekOrigin.Begin);
		outputStream.SetLength(0L);
		uint num = (uint)inputStream.Length;
		uint num2 = (num + base.DataSize - 1) / base.DataSize;
		uint num3 = num2;
		base.Filesize = num;
		base.PacketsSent = 0u;
		while (num3 != 0)
		{
			bool flag = false;
			byte b = base.MaxGridWidth;
			while (!flag && b >= base.MinGridWidth)
			{
				uint num4 = (uint)(b * b);
				uint num5 = (uint)(2 * b);
				uint num6 = num4 + num5;
				if (num3 > num4)
				{
					FecEncodeGridPackets(inputStream, outputStream, b, base.DataSize * num4);
					num -= base.DataSize * num4;
					num3 -= num4;
					flag = true;
					base.PacketsSent += num6;
				}
				else if (num3 == num4)
				{
					FecEncodeGridPackets(inputStream, outputStream, b, num);
					num = 0u;
					num3 = 0u;
					flag = true;
					base.PacketsSent += num6;
				}
				b--;
			}
			if (!flag)
			{
				switch (num3)
				{
				case 2u:
					FecEncodeTwoPackets(inputStream, outputStream, num);
					num = 0u;
					num3 = 0u;
					flag = true;
					base.PacketsSent += 3u;
					break;
				case 1u:
					FecEncodeOnePacket(inputStream, outputStream, num);
					num = 0u;
					num3 = 0u;
					flag = true;
					base.PacketsSent += 2u;
					break;
				default:
					FecEncodeTwoPackets(inputStream, outputStream, (uint)(base.DataSize * 2));
					num -= (uint)(base.DataSize * 2);
					num3 -= 2;
					flag = true;
					base.PacketsSent += 3u;
					break;
				}
			}
			if (!flag)
			{
				return 0u;
			}
		}
		return base.PacketsSent;
	}

	private void FecEncodeOnePacket(Stream inputStream, Stream outputStream, uint decodesize)
	{
		ClearBuffer(0);
		inputStream.Read(buffers[0], 0, (int)decodesize);
		WritePacket(outputStream, 0);
		WritePacket(outputStream, 0);
	}

	private void FecEncodeTwoPackets(Stream inputStream, Stream outputStream, uint decodesize)
	{
		ClearBuffer(1);
		ClearBuffer(2);
		inputStream.Read(buffers[0], 0, base.DataSize);
		inputStream.Read(buffers[2], 0, (int)(decodesize - base.DataSize));
		FecBuffer(0, 2, 1);
		WritePacket(outputStream, 0);
		WritePacket(outputStream, 1);
		WritePacket(outputStream, 2);
	}

	private void FecEncodeGridPackets(Stream inputStream, Stream outputStream, byte gridWidth, uint decodesize)
	{
		for (byte b = 0; b < buffers.Length; b++)
		{
			ClearBuffer(b);
		}
		int num = 2 * gridWidth;
		uint num2;
		for (num2 = decodesize; num2 >= base.DataSize; num2 -= base.DataSize)
		{
			inputStream.Read(buffers[num++], 0, base.DataSize);
		}
		if (num2 != 0)
		{
			inputStream.Read(buffers[num++], 0, (int)num2);
		}
		for (int i = 0; i < gridWidth; i++)
		{
			FecRow(gridWidth, i);
			FecColumn(gridWidth, i);
		}
		for (int j = 0; j <= gridWidth; j++)
		{
			int num3 = j;
			int num4 = 0;
			while (num4 <= gridWidth && num3 <= gridWidth)
			{
				int bufferIndex = GetBufferIndex(gridWidth, num3, num4);
				if (bufferIndex >= 0)
				{
					WritePacket(outputStream, bufferIndex);
				}
				num4++;
				num3++;
			}
		}
		for (int k = 1; k <= gridWidth; k++)
		{
			int num5 = k;
			int num6 = 0;
			while (num6 <= gridWidth && num5 <= gridWidth)
			{
				int bufferIndex2 = GetBufferIndex(gridWidth, num6, num5);
				if (bufferIndex2 >= 0)
				{
					WritePacket(outputStream, bufferIndex2);
				}
				num6++;
				num5++;
			}
		}
	}

	private void FecBuffer(byte b1, byte b2, byte p1)
	{
		XOrBuffer(p1, b1);
		XOrBuffer(p1, b2);
	}

	private void FecRow(int gridWidth, int row)
	{
		for (int i = 0; i < gridWidth; i++)
		{
			int playloadBufferIndex = GetPlayloadBufferIndex(gridWidth, i, row);
			XOrBuffer(row, playloadBufferIndex);
		}
	}

	private void FecColumn(int gridWidth, int col)
	{
		for (int i = 0; i < gridWidth; i++)
		{
			int playloadBufferIndex = GetPlayloadBufferIndex(gridWidth, col, i);
			XOrBuffer(gridWidth + col, playloadBufferIndex);
		}
	}

	private int GetBufferIndex(int gridWidth, int col, int row)
	{
		if (col < gridWidth && row < gridWidth)
		{
			return GetPlayloadBufferIndex(gridWidth, col, row);
		}
		if (row == gridWidth && col < gridWidth)
		{
			return gridWidth + col;
		}
		if (col == gridWidth && row < gridWidth)
		{
			return row;
		}
		return -1;
	}

	private int GetPlayloadBufferIndex(int gridWidth, int col, int row)
	{
		return gridWidth * 2 + row * gridWidth + col;
	}
}
