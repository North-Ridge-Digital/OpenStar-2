using System;

namespace TWC.Util.Task;

public abstract class IOTaskBase : AbstractTask
{
	public delegate void DataRead(ref byte[] InputBytes, int NumRead);

	public delegate void DataWritten(ref byte[] OutpuBytes, int Offset, int NumWritten);

	public delegate void Closed(IOTaskBase aio);

	protected byte[] ChunkBuffer;

	public event Closed OnClosed;

	public IOTaskBase(int ChunkSize)
	{
		if (ChunkSize <= 0)
		{
			throw new ArgumentException("BufSize must be > 0, fool");
		}
		ChunkBuffer = new byte[ChunkSize];
	}

	protected void SignalClose()
	{
		try
		{
			if (this.OnClosed != null)
			{
				this.OnClosed(this);
			}
		}
		catch (Exception e)
		{
			SignalException(e);
			Stop();
		}
	}
}
