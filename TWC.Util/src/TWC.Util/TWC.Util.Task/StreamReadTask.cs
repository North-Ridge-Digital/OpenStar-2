using System;
using System.IO;

namespace TWC.Util.Task;

public class StreamReadTask : ReadTaskBase
{
	private bool running;

	private bool needStop;

	private bool open;

	private Stream stream;

	public StreamReadTask(Stream s, int chunkSize)
		: base(chunkSize)
	{
		base.Description = $"StreamReadTask({s}, {chunkSize})";
		stream = s;
		open = true;
	}

	public override void Start()
	{
		base.Start();
		running = true;
		SignalStart();
		StartRead();
	}

	public override void Stop()
	{
		base.Stop();
		lock (this)
		{
			if (running)
			{
				needStop = true;
				if (open)
				{
					open = false;
					stream.Close();
					SignalClose();
				}
			}
		}
	}

	public static StreamReadTask CreateWithReader(Stream s, int iSize, ChunkReader.ChunkProcessor p, string separator, bool keepSeparator)
	{
		StreamReadTask streamReadTask = new StreamReadTask(s, iSize);
		ChunkReader chunkReader = new ChunkReader(separator, keepSeparator);
		chunkReader.ChunkReceived += p;
		streamReadTask.OnRead += chunkReader.Ingest;
		return streamReadTask;
	}

	private void StartRead()
	{
		try
		{
			stream.BeginRead(ChunkBuffer, 0, ChunkBuffer.Length, ReadComplete, null);
		}
		catch (ObjectDisposedException)
		{
		}
		catch (Exception e)
		{
			SignalException(e);
			lock (this)
			{
				doStop();
			}
		}
	}

	private void ReadComplete(IAsyncResult res)
	{
		int num = 0;
		try
		{
			num = stream.EndRead(res);
		}
		catch (ObjectDisposedException)
		{
		}
		catch (Exception e)
		{
			SignalException(e);
			lock (this)
			{
				doStop();
				return;
			}
		}
		lock (this)
		{
			if (needStop || num == 0)
			{
				doStop();
				return;
			}
		}
		SignalRead(num);
		StartRead();
	}

	private void doStop()
	{
		try
		{
			if (open)
			{
				open = false;
				stream.Close();
				stream.Dispose();
				stream = null;
				SignalClose();
			}
		}
		catch
		{
		}
		running = false;
		needStop = false;
		SignalStop();
	}
}
