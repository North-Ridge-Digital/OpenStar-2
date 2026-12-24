using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;
using TWC.Util.DataProvider;

namespace TWC.Msg;

public abstract class DgMsg : Msg
{
	protected class Segment
	{
		public enum Type
		{
			CmdSegment,
			FileSegment
		}

		public Type type;

		public IDataProvider provider;

		public string fileName;

		public DgPacket.Compression compressionType;

		public DgPacket.Flags flags;

		public Segment(Type type, IDataProvider provider)
			: this(type, provider, DgPacket.Flags.None)
		{
		}

		public Segment(Type type, IDataProvider provider, DgPacket.Flags flags)
		{
			this.type = type;
			this.provider = provider;
			this.flags = flags;
		}
	}

	private uint id;

	private uint timeout;

	private DgPacket.MsgType msgType;

	private byte transmitCnt;

	private byte curTransmission;

	private LinkedList<Segment> segments = new LinkedList<Segment>();

	private LinkedListNode<Segment> current;

	private byte segNum;

	private uint pktNum;

	public uint Id
	{
		get
		{
			return id;
		}
		set
		{
			id = value;
		}
	}

	public uint Timeout
	{
		get
		{
			return timeout;
		}
		set
		{
			timeout = value;
		}
	}

	public override uint MaxPacketSize => 1423u;

	protected DgMsg(DgPacket.MsgType msgType)
		: this(msgType, 1)
	{
	}

	protected DgMsg(DgPacket.MsgType msgType, byte transmitCnt)
	{
		this.msgType = msgType;
		this.transmitCnt = transmitCnt;
	}

	public override uint CalcMsgXmitSize()
	{
		if (segments.Count == 0)
		{
			return 0u;
		}
		uint num = 0u;
		uint num2 = 0u;
		num += 8;
		foreach (Segment segment in segments)
		{
			num += 8;
			num += segment.provider.Count;
			if (segment.type == Segment.Type.FileSegment)
			{
				num += 8;
				num += (uint)segment.fileName.Length;
			}
			num2 += segment.provider.Count / 1405;
			if (num % 1405 != 0)
			{
				num2++;
			}
		}
		num += num2 * 18;
		return num * transmitCnt;
	}

	public override uint CalcMsgPacketCount()
	{
		if (segments.Count == 0)
		{
			return 0u;
		}
		LinkedListNode<Segment> linkedListNode = segments.First;
		uint num = 0u;
		while (linkedListNode != null)
		{
			num += CalcSegPacketCount(linkedListNode.Value);
			linkedListNode = linkedListNode.Next;
		}
		return num * transmitCnt;
	}

	public override void Start()
	{
		curTransmission = 0;
		StartTransmission();
	}

	public override uint GetNextPacket(ref byte[] buf, uint offset)
	{
		return GetNextPacketFromSegment(ref buf, offset);
	}

	protected unsafe uint GetNextPacketFromSegment(ref byte[] buf, uint offset)
	{
		if (current == null)
		{
			return 0u;
		}
		bool hasMsgHdr = false;
		bool hasSegHdr = false;
		bool hasFileHdr = false;
		Segment value = current.Value;
		uint offset2 = offset;
		CalcCurPacketSize(out hasMsgHdr, out hasSegHdr, out hasFileHdr, out var packetSize, out var payloadSize);
		DgPacket.PacketHeader pktHdr = new DgPacket.PacketHeader
		{
			hdrLen = 18,
			pktLen = (ushort)(packetSize - 18),
			vers = 1,
			flags = value.flags,
			msgId = Id,
			pktNum = pktNum,
			segNum = segNum,
			checksum = 0,
			unused = 0
		};
		DgPacket.MakeNetworkByteOrder(ref pktHdr);
		CopyTo((IntPtr)(&pktHdr), ref buf, ref offset2, 18);
		if (hasMsgHdr)
		{
			DgPacket.MessageHeader msgHdr = new DgPacket.MessageHeader
			{
				hdrLen = 8,
				nSeg = (byte)segments.Count,
				msgType = msgType,
				unused = 0,
				msgTimeOut = Timeout
			};
			DgPacket.MakeNetworkByteOrder(ref msgHdr);
			CopyTo((IntPtr)(&msgHdr), ref buf, ref offset2, 8);
		}
		if (hasSegHdr)
		{
			DgPacket.SegmentHeader segHdr = new DgPacket.SegmentHeader
			{
				hdrLen = 8,
				pktCount = CalcSegPacketCount(value),
				encoding = 0,
				compression = value.compressionType,
				unused = 0
			};
			DgPacket.MakeNetworkByteOrder(ref segHdr);
			CopyTo((IntPtr)(&segHdr), ref buf, ref offset2, 8);
		}
		if (hasFileHdr)
		{
			DgPacket.FileDataHeader fileHdr = new DgPacket.FileDataHeader
			{
				hdrLen = 8,
				fSize = value.provider.Count,
				nameLen = (ushort)value.fileName.Length,
				unused = 0
			};
			DgPacket.MakeNetworkByteOrder(ref fileHdr);
			CopyTo((IntPtr)(&fileHdr), ref buf, ref offset2, 8);
			string fileName = value.fileName;
			Encoding.UTF8.GetBytes(fileName, 0, fileName.Length, buf, (int)offset2);
			offset2 += (uint)fileName.Length;
		}
		if (payloadSize > 0)
		{
			value.provider.GetNextBytes(ref buf, offset2, payloadSize);
			offset2 += payloadSize;
		}
		if (value.provider.CountRemaining != 0)
		{
			pktNum++;
		}
		else
		{
			current = current.Next;
			segNum++;
			pktNum = 0u;
			if (current == null && ++curTransmission < transmitCnt)
			{
				StartTransmission();
			}
		}
		return offset2 - offset;
	}

	protected uint CalcSegPacketCount(Segment seg)
	{
		uint count = seg.provider.Count;
		uint num = count / 1405;
		if (count % 1405 != 0)
		{
			num++;
		}
		return num + 1;
	}

	protected void CalcCurPacketSize(out bool hasMsgHdr, out bool hasSegHdr, out bool hasFileHdr, out ushort packetSize, out ushort payloadSize)
	{
		Segment value = current.Value;
		hasMsgHdr = false;
		hasSegHdr = false;
		hasFileHdr = false;
		packetSize = 18;
		if (pktNum == 0)
		{
			payloadSize = 0;
			if (segNum == 0)
			{
				hasMsgHdr = true;
				packetSize += 8;
			}
			hasSegHdr = true;
			packetSize += 8;
			if (value.type == Segment.Type.FileSegment)
			{
				hasFileHdr = true;
				packetSize += 8;
				packetSize += (ushort)value.fileName.Length;
			}
		}
		else
		{
			payloadSize = (ushort)Math.Min((uint)(1423 - packetSize), value.provider.CountRemaining);
			packetSize += payloadSize;
		}
	}

	protected void AddSegment(Segment seg)
	{
		segments.AddLast(seg);
	}

	private void StartTransmission()
	{
		foreach (Segment segment in segments)
		{
			segment.provider.Start();
		}
		current = segments.First;
		segNum = 0;
		pktNum = 0u;
	}

	private void CopyTo(IntPtr ptr, ref byte[] buf, ref uint offset, byte cnt)
	{
		Marshal.Copy(ptr, buf, (int)offset, cnt);
		offset += cnt;
	}

	protected override void DisposeManaged()
	{
		foreach (Segment segment in segments)
		{
			segment.provider.Dispose();
		}
		segments.Clear();
	}
}
