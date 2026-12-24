using System;
using System.IO;

namespace TWC.Util.Task;

public class StreamWriteTask : WriteTaskBase
{
	private Stream OutStream;

	private DocBuffer Buffer;

	private bool WriteInProgress;

	private bool Running;

	private bool ClosedStream;

	public StreamWriteTask(Stream s, int chunkSize, int maxBuffer)
		: base(chunkSize)
	{
		base.Description = $"StreamWriteTask({s}, {chunkSize}, {maxBuffer})";
		OutStream = s;
		Buffer = new DocBuffer(maxBuffer);
	}

	public override void Start()
	{
		base.Start();
		Running = true;
		Buffer.Clear();
		SignalStart();
	}

	public override void Stop()
	{
		base.Stop();
		lock (this)
		{
			if (Running)
			{
				Running = false;
				if (!ClosedStream)
				{
					OutStream.Close();
					OutStream.Dispose();
					ClosedStream = true;
				}
				SignalStop();
			}
		}
	}

	public override bool Write(string[] data)
	{
		lock (this)
		{
			foreach (string s in data)
			{
				if (!Buffer.Append(s))
				{
					return false;
				}
			}
			if (!WriteInProgress)
			{
				StartWrite();
			}
		}
		return true;
	}

	public override bool Write(string s)
	{
		lock (this)
		{
			if (!Buffer.Append(s))
			{
				return false;
			}
			if (!WriteInProgress)
			{
				StartWrite();
			}
		}
		return true;
	}

	private void StartWrite()
	{
		if (!Running)
		{
			return;
		}
		WriteInProgress = true;
		int num = Buffer.Drain(ref ChunkBuffer);
		try
		{
			OutStream.BeginWrite(ChunkBuffer, 0, num, OnWriteComplete, num);
		}
		catch (ObjectDisposedException)
		{
		}
		catch (Exception e)
		{
			SignalException(e);
			Stop();
		}
	}

	private void OnWriteComplete(IAsyncResult result)
	{
		int numWritten = (int)result.AsyncState;
		try
		{
			OutStream.EndWrite(result);
		}
		catch (ObjectDisposedException)
		{
			return;
		}
		catch (Exception e)
		{
			SignalException(e);
			Stop();
			return;
		}
		SignalWrite(0, numWritten);
		lock (this)
		{
			if (Buffer.Length > 0)
			{
				StartWrite();
			}
			else
			{
				WriteInProgress = false;
			}
		}
	}
}
