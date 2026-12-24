using System.IO;
using TWC.Util.DataProvider;

namespace TWC.Msg;

public class DgCmdMsg : DgMsg
{
	public DgCmdMsg()
		: base(DgPacket.MsgType.Command)
	{
	}

	public DgCmdMsg(string[] segs)
		: base(DgPacket.MsgType.Command)
	{
		foreach (string str in segs)
		{
			AddSegment(str);
		}
	}

	public DgCmdMsg(IDataProvider[] segs)
		: base(DgPacket.MsgType.Command)
	{
		foreach (IDataProvider dp in segs)
		{
			AddSegment(dp);
		}
	}

	public void AddSegment(IDataProvider dp)
	{
		AddSegment(new Segment(Segment.Type.CmdSegment, dp));
	}

	public void AddSegment(string str)
	{
		AddSegment(new StringDataProvider(str));
	}

	public void AddSegment(Stream stream)
	{
		AddSegment(new StreamDataProvider(stream));
	}

	public void AddSegmentFromUri(string uri)
	{
		AddSegment(StreamDataProvider.MakeFromUri(uri));
	}
}
