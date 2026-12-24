using System;
using System.Collections.Generic;
using System.IO;
using TWC.I2.MsgEncode.FEC.Decoder;
using TWC.SE.Util.BackChannelEvents;
using TWC.Util;

namespace TWC.I2.MsgEncode.FEC;

public abstract class FecDecoder
{
	public static string TempFolder;

	private Dictionary<uint, long> packetOffsets;

	protected uint decodebuffercount;

	protected bool[] validbuffers;

	protected int validbuffercount;

	protected ushort[] buffersize;

	protected byte[][] buffers;

	private Stream inputStream;

	private uint filesize;

	private uint packetsRead;

	private ushort packetSize;

	public ushort PacketSize => packetSize;

	public ushort HeaderSize => 9;

	public ushort DataSize => (ushort)(PacketSize - HeaderSize);

	protected uint PacketsRead
	{
		get
		{
			return packetsRead;
		}
		set
		{
			packetsRead = value;
		}
	}

	protected uint Filesize => filesize;

	protected Stream InputStream => inputStream;

	public static bool DecodeFile(ushort packetSize, string fname, string tempFolder)
	{
		TempFolder = tempFolder;
		string tempFileName = Toolbox.GetTempFileName(FecEncoder.TempFolder, "fecdecoder");
		try
		{
			using BufferedStream bufferedStream = new BufferedStream(new FileStream(fname, FileMode.Open, FileAccess.ReadWrite));
			using BufferedStream bufferedStream2 = new BufferedStream(new FileStream(tempFileName, FileMode.OpenOrCreate));
			bool flag = Decode(packetSize, bufferedStream, fname, bufferedStream2);
			if (flag)
			{
				bufferedStream.SetLength(0L);
				bufferedStream2.Seek(0L, SeekOrigin.Begin);
				Toolbox.CopyStream(bufferedStream2, bufferedStream);
			}
			return flag;
		}
		finally
		{
			File.Delete(tempFileName);
		}
	}

	public static bool Decode(ushort packetSize, Stream inputStream, string inputStreamName, Stream outputStream)
	{
		if (!FecPacketHeader.Find(inputStream, packetSize, out var encoding, out var num, out var minGridWidth, out var maxGridWidth))
		{
			return false;
		}
		FecDecoder fecDecoder = null;
		switch (encoding)
		{
		case FecEncoding.None:
			fecDecoder = new None(inputStream, packetSize, num);
			break;
		case FecEncoding.Version1:
			fecDecoder = new Version1(inputStream, packetSize, num, minGridWidth, maxGridWidth);
			break;
		default:
			return false;
		}
		int recoveredUnits = 0;
		int missingUnits = 0;
		bool hadLoss = fecDecoder.ReadPacketOffsets(inputStream, out recoveredUnits, out missingUnits);
		bool flag = fecDecoder.Decode(outputStream);
		EventLogger.LogEvent(new FECEvent(inputStreamName, flag, hadLoss, recoveredUnits, missingUnits));
		return flag;
	}

	public abstract bool Decode(Stream outputStream);

	protected FecDecoder(Stream inputStream, ushort packetSize, uint filesize)
	{
		this.inputStream = inputStream;
		this.packetSize = packetSize;
		this.filesize = filesize;
		packetsRead = 0u;
		validbuffercount = 0;
		packetOffsets = new Dictionary<uint, long>();
	}

	protected void ReadPackets(Stream inputStream, uint numBuffers, uint decodeSize)
	{
		InvalidateBuffers();
		decodebuffercount = numBuffers;
		for (uint num = 0u; num < decodebuffercount; num++)
		{
			packetsRead++;
			buffersize[num] = DataSize;
			if (num == numBuffers - 1)
			{
				buffersize[num] = (ushort)decodeSize;
			}
			else
			{
				decodeSize -= DataSize;
			}
			if (packetOffsets.TryGetValue(packetsRead, out var value))
			{
				inputStream.Seek(value, SeekOrigin.Begin);
				inputStream.Read(buffers[num], 0, DataSize);
				validbuffers[num] = true;
				validbuffercount++;
			}
			else
			{
				ClearBuffer(num);
			}
		}
	}

	protected void AllocateBuffers(int count)
	{
		validbuffers = new bool[count];
		buffers = new byte[count][];
		buffersize = new ushort[count];
		for (int i = 0; i < buffers.Length; i++)
		{
			buffers[i] = new byte[DataSize];
		}
		InvalidateBuffers();
	}

	protected void ClearBuffer(uint dest)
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

	private bool ReadPacketOffsets(Stream inputStream, out int recoveredUnits, out int missingUnits)
	{
		bool result = false;
		recoveredUnits = 0;
		missingUnits = 0;
		FecPacketHeader fecPacketHeader = new FecPacketHeader();
		packetOffsets.Clear();
		inputStream.Seek(0L, SeekOrigin.Begin);
		while (inputStream.Position <= inputStream.Length - PacketSize)
		{
			fecPacketHeader.Read(inputStream);
			if (fecPacketHeader.IsValid())
			{
				uint key = fecPacketHeader.PacketId();
				if (!packetOffsets.ContainsKey(key))
				{
					packetOffsets.Add(key, inputStream.Position);
				}
				recoveredUnits++;
			}
			else
			{
				result = true;
				missingUnits++;
			}
			inputStream.Seek(DataSize, SeekOrigin.Current);
		}
		return result;
	}

	private void InvalidateBuffers()
	{
		for (int i = 0; i < validbuffers.Length; i++)
		{
			validbuffers[i] = false;
		}
		validbuffercount = 0;
	}
}
