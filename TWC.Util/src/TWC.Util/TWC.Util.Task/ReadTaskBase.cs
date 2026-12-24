using System;

namespace TWC.Util.Task;

public abstract class ReadTaskBase : IOTaskBase
{
	public event DataRead OnRead;

	public ReadTaskBase(int BufSize)
		: base(BufSize)
	{
	}

	protected void SignalRead(int NumRead)
	{
		try
		{
			if (this.OnRead != null)
			{
				this.OnRead(ref ChunkBuffer, NumRead);
			}
		}
		catch (Exception e)
		{
			SignalException(e);
			Stop();
		}
	}
}
