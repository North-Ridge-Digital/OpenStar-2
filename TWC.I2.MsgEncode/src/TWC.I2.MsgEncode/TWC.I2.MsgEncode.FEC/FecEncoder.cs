using System;
using System.IO;
using TWC.I2.MsgEncode.FEC.Encoder;
using TWC.Util;

namespace TWC.I2.MsgEncode.FEC;

public abstract class FecEncoder
{
	public static string TempFolder;

	public static string FileName;

	protected byte[][] buffers;

	private FecPacketHeader header;

	private FecEncoding encoding;

	private uint filesize;

	private uint packetsSent;

	private byte minGridWidth;

	private byte maxGridWidth;

	private ushort packetSize;

	public ushort PacketSize => packetSize;

	public ushort HeaderSize => 9;

	public ushort DataSize => (ushort)(PacketSize - HeaderSize);

	public FecEncoding Encoding => encoding;

	public byte MinGridWidth => minGridWidth;

	public byte MaxGridWidth => maxGridWidth;

	protected abstract int BufferCount { get; }

	protected uint PacketsSent
	{
		get
		{
			return packetsSent;
		}
		set
		{
			packetsSent = value;
		}
	}

	protected uint Filesize
	{
		get
		{
			return filesize;
		}
		set
		{
			filesize = value;
		}
	}

	public static uint EncodeFile(FecEncoding encoding, ushort packetSize, byte minGridWidth, byte maxGridWidth, string fname)
	{
		FecEncoder fecEncoder = Create(encoding, packetSize, minGridWidth, maxGridWidth);
		using BufferedStream bufferedStream = new BufferedStream(new FileStream(fname, FileMode.Open, FileAccess.ReadWrite));
		return fecEncoder.Encode(bufferedStream, bufferedStream);
	}

	public static uint EncodeFile(FecEncoding encoding, ushort packetSize, byte minGridWidth, byte maxGridWidth, string fname, string tempFolder)
	{
		TempFolder = tempFolder;
		FileName = fname;
		FecEncoder fecEncoder = Create(encoding, packetSize, minGridWidth, maxGridWidth);
		using BufferedStream bufferedStream = new BufferedStream(new FileStream(fname, FileMode.Open, FileAccess.ReadWrite));
		return fecEncoder.Encode(bufferedStream, bufferedStream);
	}

	public static FecEncoder Create(FecEncoding encoding, ushort packetSize, byte minGridWidth, byte maxGridWidth)
	{
		return encoding switch
		{
			FecEncoding.None => new None(packetSize), 
			FecEncoding.Version1 => new Version1(packetSize, minGridWidth, maxGridWidth), 
			_ => null, 
		};
	}

	public uint Encode(string src, string dst)
	{
		using Stream inputStream = File.OpenRead(src);
		using Stream outputStream = File.OpenWrite(dst);
		return Encode(inputStream, outputStream);
	}

	public uint Encode(Stream inputStream, Stream outputStream)
	{
		string tempFileName = Toolbox.GetTempFileName(TempFolder, "stream");
		try
		{
			using BufferedStream bufferedStream = new BufferedStream(new FileStream(tempFileName, FileMode.OpenOrCreate));
			uint num = InternalEncode(inputStream, bufferedStream);
			bufferedStream.Seek(0L, SeekOrigin.Begin);
			if (MaxGridWidth > 0)
			{
				int num2 = (MaxGridWidth + 1) * (MaxGridWidth + 1) - 1;
				int num3 = 0;
				int num4 = 0;
				uint num5 = 0u;
				while (num5 < num)
				{
					int num6 = num4 * num2 + num3;
					if (num6 > num)
					{
						num3++;
						num4 = 0;
						num6 = num4 * num2 + num3;
					}
					outputStream.Seek(num6 * PacketSize, SeekOrigin.Begin);
					Toolbox.CopyStream(bufferedStream, outputStream, PacketSize);
					num5++;
					num4++;
				}
			}
			else
			{
				Toolbox.CopyStream(bufferedStream, outputStream);
			}
			return num;
		}
		finally
		{
			File.Delete(tempFileName);
		}
	}

	protected abstract uint InternalEncode(Stream inputStream, Stream outputStream);

	protected FecEncoder(FecEncoding encoding, ushort packetSize, byte minGridWidth, byte maxGridWidth)
	{
		this.packetSize = packetSize;
		this.minGridWidth = minGridWidth;
		this.maxGridWidth = maxGridWidth;
		this.encoding = encoding;
		header = new FecPacketHeader();
		filesize = 0u;
		packetsSent = 0u;
		buffers = new byte[BufferCount][];
		for (int i = 0; i < buffers.Length; i++)
		{
			buffers[i] = new byte[DataSize];
		}
	}

	protected void WritePacket(Stream outputStream, int buffer)
	{
		header.Set((uint)(packetsSent + buffer + 1), Encoding, MinGridWidth, MaxGridWidth, filesize);
		header.Write(outputStream);
		outputStream.Write(buffers[buffer], 0, DataSize);
	}

	protected void ClearBuffer(int dest)
	{
		Array.Clear(buffers[dest], 0, buffers[dest].Length);
	}

	protected void XOrBuffer(int dest, int source)
	{
		for (int i = 0; i < DataSize; i++)
		{
			buffers[dest][i] ^= buffers[source][i];
		}
	}
}
