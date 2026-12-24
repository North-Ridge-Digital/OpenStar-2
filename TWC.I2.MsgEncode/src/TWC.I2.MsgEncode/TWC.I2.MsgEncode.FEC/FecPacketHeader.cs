using System.IO;

namespace TWC.I2.MsgEncode.FEC;

public class FecPacketHeader
{
	public const int Length = 9;

	private byte[] data = new byte[9];

	public uint PacketId()
	{
		return (uint)(data[0] + (data[1] << 8) + (data[2] << 16) + (data[3] << 24));
	}

	public FecEncoding Encoding()
	{
		return (FecEncoding)data[4];
	}

	public uint Filesize()
	{
		return (uint)(data[5] + (data[6] << 8) + (data[7] << 16) + (data[8] << 24));
	}

	public byte MinGridWidth()
	{
		return data[5];
	}

	public byte MaxGridWidth()
	{
		return data[6];
	}

	public void Set(uint packetId, FecEncoding encoding, byte minGridWidth, byte maxGridWidth, uint filesize)
	{
		data[0] = (byte)(packetId & 0xFF);
		data[1] = (byte)((packetId >> 8) & 0xFF);
		data[2] = (byte)((packetId >> 16) & 0xFF);
		data[3] = (byte)((packetId >> 24) & 0xFF);
		data[4] = (byte)encoding;
		if (HasFilesize())
		{
			data[5] = (byte)(filesize & 0xFF);
			data[6] = (byte)((filesize >> 8) & 0xFF);
			data[7] = (byte)((filesize >> 16) & 0xFF);
			data[8] = (byte)((filesize >> 24) & 0xFF);
		}
		else
		{
			data[5] = minGridWidth;
			data[6] = maxGridWidth;
			data[7] = 0;
			data[8] = 0;
		}
	}

	public bool IsValid()
	{
		return PacketId() != 0;
	}

	public bool HasFilesize()
	{
		if (Encoding() == FecEncoding.None)
		{
			return true;
		}
		if (PacketId() <= 4 || PacketId() % 2 == 1)
		{
			return true;
		}
		return false;
	}

	public bool HasGridWidth()
	{
		return !HasFilesize();
	}

	public void Write(Stream stream)
	{
		stream.Write(data, 0, data.Length);
	}

	public void Read(Stream stream)
	{
		stream.Read(data, 0, data.Length);
	}

	public static bool Find(Stream stream, ushort packetSize, out FecEncoding encoding, out uint filesize, out byte minGridWidth, out byte maxGridWidth)
	{
		int num = packetSize - 9;
		FecPacketHeader fecPacketHeader = new FecPacketHeader();
		bool flag = false;
		bool flag2 = false;
		minGridWidth = 1;
		maxGridWidth = 0;
		filesize = 0u;
		encoding = FecEncoding.None;
		stream.Seek(0L, SeekOrigin.Begin);
		while (stream.Position <= stream.Length - packetSize)
		{
			fecPacketHeader.Read(stream);
			if (fecPacketHeader.IsValid() && fecPacketHeader.HasFilesize())
			{
				flag = true;
				encoding = fecPacketHeader.Encoding();
				filesize = fecPacketHeader.Filesize();
				uint num2 = (uint)((filesize + num - 1) / num);
				if (encoding == FecEncoding.None || num2 <= 4)
				{
					flag2 = true;
				}
			}
			if (fecPacketHeader.IsValid() && fecPacketHeader.HasGridWidth())
			{
				flag2 = true;
				encoding = fecPacketHeader.Encoding();
				minGridWidth = fecPacketHeader.MinGridWidth();
				maxGridWidth = fecPacketHeader.MaxGridWidth();
			}
			if (flag && flag2)
			{
				return true;
			}
			stream.Seek(num, SeekOrigin.Current);
		}
		return false;
	}
}
