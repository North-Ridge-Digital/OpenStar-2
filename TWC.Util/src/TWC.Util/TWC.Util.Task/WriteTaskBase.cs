using System;

namespace TWC.Util.Task;

public abstract class WriteTaskBase : IOTaskBase
{
	public event DataWritten OnWrite;

	public WriteTaskBase(int BufSize)
		: base(BufSize)
	{
	}

	public abstract bool Write(string[] data);

	public abstract bool Write(string s);

	protected void SignalWrite(int Offset, int NumWritten)
	{
		try
		{
			if (this.OnWrite != null)
			{
				this.OnWrite(ref ChunkBuffer, Offset, NumWritten);
			}
		}
		catch (Exception e)
		{
			SignalException(e);
			Stop();
		}
	}
}
