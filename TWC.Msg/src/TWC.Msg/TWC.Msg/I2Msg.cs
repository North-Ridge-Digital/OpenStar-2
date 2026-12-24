using System.IO;
using TWC.Util.DataProvider;

namespace TWC.Msg;

public sealed class I2Msg : DgMsg
{
	public I2Msg(string fname)
		: this(File.OpenRead(fname), 3)
	{
	}

	public I2Msg(string fname, byte numCompletionPkts)
		: this(File.OpenRead(fname), numCompletionPkts)
	{
	}

	public I2Msg(Stream stream)
		: this(stream, 0)
	{
	}

	public I2Msg(Stream stream, byte numCompletionPkts)
		: base(DgPacket.MsgType.I2)
	{
		AddSegment(new Segment(Segment.Type.CmdSegment, new StreamDataProvider(stream)));
		for (byte b = 0; b < numCompletionPkts; b++)
		{
			AddSegment(new Segment(Segment.Type.CmdSegment, new StringDataProvider("This is a test"), DgPacket.Flags.Completed));
		}
	}
}
