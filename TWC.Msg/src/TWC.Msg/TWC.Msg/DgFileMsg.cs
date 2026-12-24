using System.IO;
using TWC.Util.DataProvider;

namespace TWC.Msg;

public class DgFileMsg : DgMsg
{
	public enum SegmentId
	{
		Interest,
		Pre,
		File,
		Post
	}

	private Segment interestSeg = new Segment(Segment.Type.CmdSegment, new NullDataProvider());

	private Segment preSeg = new Segment(Segment.Type.CmdSegment, new NullDataProvider());

	private Segment fileSeg = new Segment(Segment.Type.FileSegment, new NullDataProvider());

	private Segment postSeg = new Segment(Segment.Type.CmdSegment, new NullDataProvider());

	public string DestinationFileName
	{
		get
		{
			return fileSeg.fileName;
		}
		set
		{
			fileSeg.fileName = value;
		}
	}

	public DgFileMsg()
		: base(DgPacket.MsgType.File)
	{
		AddSegment(interestSeg);
		AddSegment(preSeg);
		AddSegment(fileSeg);
		AddSegment(postSeg);
	}

	public void AddSegment(SegmentId segId, IDataProvider provider, DgPacket.Compression compressionType)
	{
		switch (segId)
		{
		case SegmentId.Interest:
			interestSeg.provider = provider;
			interestSeg.compressionType = compressionType;
			break;
		case SegmentId.Pre:
			preSeg.provider = provider;
			preSeg.compressionType = compressionType;
			break;
		case SegmentId.File:
			fileSeg.provider = provider;
			fileSeg.compressionType = compressionType;
			break;
		case SegmentId.Post:
			postSeg.provider = provider;
			postSeg.compressionType = compressionType;
			break;
		}
	}

	public void AddSegment(SegmentId segId, string s)
	{
		AddSegment(segId, new StringDataProvider(s), DgPacket.Compression.None);
	}

	public void AddSegment(SegmentId segId, Stream stream)
	{
		AddSegment(segId, stream, DgPacket.Compression.None);
	}

	public void AddSegment(SegmentId segId, Stream stream, DgPacket.Compression compressionType)
	{
		switch (compressionType)
		{
		case DgPacket.Compression.None:
			AddSegment(segId, new StreamDataProvider(stream), compressionType);
			break;
		case DgPacket.Compression.GZip:
			AddSegment(segId, new GZipDataProvider(stream), compressionType);
			break;
		}
	}

	public void AddSegmentFromUri(SegmentId segId, string uri)
	{
		AddSegmentFromUri(segId, uri, DgPacket.Compression.None);
	}

	public void AddSegmentFromUri(SegmentId segId, string uri, DgPacket.Compression compressionType)
	{
		switch (compressionType)
		{
		case DgPacket.Compression.None:
			AddSegment(segId, StreamDataProvider.MakeFromUri(uri), compressionType);
			break;
		case DgPacket.Compression.GZip:
			AddSegment(segId, GZipDataProvider.MakeFromUri(uri), compressionType);
			break;
		}
	}
}
