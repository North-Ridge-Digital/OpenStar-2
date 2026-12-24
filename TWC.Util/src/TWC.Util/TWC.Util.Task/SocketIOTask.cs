using System;
using System.Net;
using System.Net.Sockets;
using System.Threading;

namespace TWC.Util.Task;

public class SocketIOTask : DisposableAbstractTask
{
	public delegate void DataRead(ref byte[] BytesRead, int NumRead);

	public delegate void DataWritten(ref byte[] BytesWritten, int Offset, int NumWritten);

	public delegate void RemoteClosed(IPEndPoint local, IPEndPoint remote);

	public IPEndPoint RemoteEndPoint;

	public IPEndPoint LocalEndPoint;

	private byte[] inputBytes;

	private byte[] outputBytes;

	[DisposableItem]
	public Socket dsocket;

	private bool hasClosed;

	private DocBuffer buff;

	private bool WriteInProgress;

	private int WriteOffset;

	private bool deferClose;

	public event DataWritten OnWrite;

	public event DataRead OnRead;

	public event RemoteClosed OnClosed;

	public SocketIOTask(Socket sock, int iSize, int oSize, int MaxOutputBuffer)
	{
		if (iSize > 0)
		{
			inputBytes = new byte[iSize];
		}
		if (oSize > 0)
		{
			outputBytes = new byte[oSize];
			buff = new DocBuffer(MaxOutputBuffer);
		}
		dsocket = sock;
		if (dsocket.Connected)
		{
			RemoteEndPoint = (IPEndPoint)dsocket.RemoteEndPoint;
		}
		LocalEndPoint = (IPEndPoint)dsocket.LocalEndPoint;
		base.Description = string.Format("SocketIOTask(H:{0} - [{1}, {2}], {3}, {4}, {5})", sock.Handle, (RemoteEndPoint != null) ? RemoteEndPoint.ToString() : "", LocalEndPoint.ToString(), iSize, oSize, MaxOutputBuffer);
	}

	public override void Start()
	{
		SignalStart();
		StartIO();
	}

	public override void Stop()
	{
		base.Stop();
		Close();
	}

	public static SocketIOTask CreateWithReader(Socket s, int iSize, int oSize, int MaxOutputBuffer, ChunkReader.ChunkProcessor p, string separator, bool keepSeparator)
	{
		ChunkReader chunkReader = new ChunkReader(separator, keepSeparator);
		SocketIOTask socketIOTask = new SocketIOTask(s, iSize, oSize, MaxOutputBuffer);
		socketIOTask.OnRead += chunkReader.Ingest;
		chunkReader.ChunkReceived += p;
		return socketIOTask;
	}

	public void Close()
	{
		doClose();
	}

	public bool Send(string[] data)
	{
		if (outputBytes == null || deferClose)
		{
			return false;
		}
		lock (this)
		{
			foreach (string s in data)
			{
				if (!buff.Append(s))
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

	public bool Send(string s)
	{
		if (outputBytes == null || deferClose)
		{
			return false;
		}
		lock (this)
		{
			if (!buff.Append(s))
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
		WriteInProgress = true;
		WriteOffset = 0;
		int num = buff.Drain(ref outputBytes);
		try
		{
			dsocket.BeginSend(outputBytes, 0, num, SocketFlags.None, OnWriteComplete, num);
		}
		catch (ObjectDisposedException)
		{
		}
		catch (Exception e)
		{
			SignalException(e);
			Close();
		}
	}

	private void OnWriteComplete(IAsyncResult result)
	{
		int num = (int)result.AsyncState;
		int num2 = 0;
		try
		{
			num2 = dsocket.EndSend(result);
		}
		catch (ObjectDisposedException)
		{
			return;
		}
		catch (Exception e)
		{
			SignalException(e);
			Close();
			return;
		}
		if (num2 <= 0)
		{
			doClose();
			return;
		}
		int num3 = num - num2;
		if (this.OnWrite != null)
		{
			this.OnWrite(ref outputBytes, WriteOffset, num2);
		}
		if (num3 != 0)
		{
			WriteOffset += num2;
			try
			{
				dsocket.BeginSend(outputBytes, WriteOffset, num3, SocketFlags.None, OnWriteComplete, num3);
				return;
			}
			catch (ObjectDisposedException)
			{
				return;
			}
			catch (Exception)
			{
				Close();
				return;
			}
		}
		lock (this)
		{
			if (buff.Length > 0)
			{
				StartWrite();
				return;
			}
			WriteInProgress = false;
			if (deferClose)
			{
				doClose();
			}
		}
	}

	public void StartIO()
	{
		if (inputBytes == null)
		{
			return;
		}
		try
		{
			dsocket.BeginReceive(inputBytes, 0, inputBytes.Length, SocketFlags.None, ReadComplete, null);
		}
		catch (ObjectDisposedException)
		{
		}
		catch (Exception e)
		{
			SignalException(e);
			Close();
		}
	}

	private void ReadComplete(IAsyncResult result)
	{
		int num = 0;
		try
		{
			num = dsocket.EndReceive(result);
		}
		catch (ObjectDisposedException)
		{
			return;
		}
		catch (Exception e)
		{
			SignalException(e);
			Close();
			return;
		}
		if (num <= 0)
		{
			doClose();
			return;
		}
		if (this.OnRead != null)
		{
			this.OnRead(ref inputBytes, num);
		}
		StartIO();
	}

	private void OnCloseTimeout(object o)
	{
		lock (this)
		{
			buff.Clear();
			doClose();
		}
	}

	private void doClose()
	{
		lock (this)
		{
			if (hasClosed)
			{
				return;
			}
			this.OnRead = null;
			this.OnWrite = null;
			if (buff != null && buff.Length > 0 && !deferClose)
			{
				deferClose = true;
				dsocket.Shutdown(SocketShutdown.Receive);
				new Timer(OnCloseTimeout, null, 10000, -1);
				return;
			}
			if (buff != null && buff.Length > 0 && deferClose)
			{
				return;
			}
			try
			{
				dsocket.Close();
			}
			catch (Exception)
			{
			}
			hasClosed = true;
		}
		if (this.OnClosed != null)
		{
			this.OnClosed(LocalEndPoint, RemoteEndPoint);
		}
		SignalStop();
	}
}
