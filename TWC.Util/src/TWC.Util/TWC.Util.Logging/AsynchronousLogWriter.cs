using System;
using System.Collections.Generic;
using System.Threading;
using System.Xml;

namespace TWC.Util.Logging;

public class AsynchronousLogWriter : Disposable
{
	public enum QueueFullProcessingOption
	{
		Block,
		Drop
	}

	public enum ThreadFailureOption
	{
		RestartThread,
		DoNothing
	}

	public enum StopMethod
	{
		ImmediateStop,
		FlushAndStop
	}

	private class LogEntry
	{
		public DateTime EntryTime;

		public Log.EntryType Type;

		public XmlDocument Doc;
	}

	private const int DISPOSETIME_SHUTDOWN_TIMEOUT = 500;

	private readonly ManualResetEvent IsDone = new ManualResetEvent(initialState: true);

	private Queue<LogEntry> logQueue = new Queue<LogEntry>();

	private object stopMethodRequestedLocker = new object();

	private StopMethod stopMethodRequested;

	private readonly ThreadFailureOption threadFailureOption;

	private readonly int threadRestartLimit;

	private readonly QueueFullProcessingOption queueFullProcessingOption;

	private readonly int queueDepthLimit = 10000;

	private readonly int maxBatchSize = 1000;

	private readonly Log.LogEntryWriter entryWriter;

	private readonly ThreadPriority consumerThreadPriority = ThreadPriority.BelowNormal;

	private Thread consumerThread;

	protected SemaphoreSlim queueInSemaphore;

	protected SemaphoreSlim queueOutSemaphore;

	protected CancellationTokenSource consumerCanceller;

	public bool IsRunning
	{
		get
		{
			if (consumerThread != null)
			{
				return !IsDone.WaitOne(0);
			}
			return false;
		}
	}

	public bool IsQueueFull => queueDepth >= queueDepthLimit;

	private StopMethod StopMethodRequested
	{
		get
		{
			lock (stopMethodRequestedLocker)
			{
				return stopMethodRequested;
			}
		}
		set
		{
			lock (stopMethodRequestedLocker)
			{
				stopMethodRequested = value;
			}
		}
	}

	private int queueDepth
	{
		get
		{
			lock (logQueue)
			{
				return logQueue.Count;
			}
		}
	}

	public AsynchronousLogWriter(Log.LogEntryWriter entryWriter, ThreadPriority priority = ThreadPriority.BelowNormal, int queueDepthLimit = 10000, QueueFullProcessingOption queueFullProcessingOption = QueueFullProcessingOption.Drop, ThreadFailureOption threadFailureOption = ThreadFailureOption.DoNothing, int threadRestartLimit = 5, int maxBatchSize = 1000)
	{
		if (entryWriter == null)
		{
			throw new ArgumentNullException("entryWriter");
		}
		if (threadFailureOption == ThreadFailureOption.RestartThread)
		{
			throw new NotImplementedException("Restart Thread not supported in this version");
		}
		this.entryWriter = entryWriter;
		consumerThreadPriority = priority;
		this.queueFullProcessingOption = queueFullProcessingOption;
		this.queueDepthLimit = queueDepthLimit;
		this.maxBatchSize = maxBatchSize;
		this.threadFailureOption = threadFailureOption;
		this.threadRestartLimit = threadRestartLimit;
	}

	protected override void DisposeManaged()
	{
		StopMethod stopMethod = StopMethod.ImmediateStop;
		Stop(stopMethod);
		WaitTillDone(500);
		if (queueInSemaphore != null)
		{
			queueInSemaphore.Dispose();
			queueInSemaphore = null;
		}
		if (queueOutSemaphore != null)
		{
			queueOutSemaphore.Dispose();
			queueOutSemaphore = null;
		}
		if (consumerCanceller != null)
		{
			consumerCanceller.Dispose();
			consumerCanceller = null;
		}
		base.DisposeManaged();
	}

	public void Close()
	{
		Dispose(disposing: true);
	}

	public void Start()
	{
		Action cancelCallback = null;
		Start(cancelCallback);
	}

	public void Start(Action cancelCallback)
	{
		if (!IsRunning)
		{
			consumerThread = new Thread(LogQueueConsumer);
			consumerThread.IsBackground = true;
			consumerThread.Priority = consumerThreadPriority;
			StopMethodRequested = StopMethod.FlushAndStop;
			consumerCanceller = new CancellationTokenSource();
			if (cancelCallback != null)
			{
				consumerCanceller.Token.Register(cancelCallback);
			}
			queueInSemaphore = new SemaphoreSlim(queueDepthLimit);
			queueOutSemaphore = new SemaphoreSlim(0);
			consumerThread.Start();
			IsDone.Reset();
		}
	}

	public bool WaitTillDone(int timeoutInMs)
	{
		if (consumerThread != null)
		{
			return IsDone.WaitOne(timeoutInMs);
		}
		return false;
	}

	public bool EnqueueLogEntry(Log.EntryType type, XmlDocument doc)
	{
		if (!IsRunning && threadFailureOption == ThreadFailureOption.RestartThread && !ForceRestart())
		{
			return false;
		}
		return queueFullProcessingOption switch
		{
			QueueFullProcessingOption.Block => EnqueueLogEntryBlocking(type, doc), 
			_ => EnqueueLogEntryDropping(type, doc), 
		};
	}

	private bool EnqueueLogEntryBlocking(Log.EntryType type, XmlDocument doc)
	{
		queueInSemaphore.Wait(consumerCanceller.Token);
		if (consumerCanceller.IsCancellationRequested)
		{
			return false;
		}
		return EnqueueLogEntryInnards(type, doc);
	}

	private bool EnqueueLogEntryDropping(Log.EntryType type, XmlDocument doc)
	{
		if (!queueInSemaphore.Wait(0))
		{
			return false;
		}
		return EnqueueLogEntryInnards(type, doc);
	}

	private bool EnqueueLogEntryInnards(Log.EntryType type, XmlDocument doc)
	{
		lock (logQueue)
		{
			logQueue.Enqueue(new LogEntry
			{
				EntryTime = DateTime.Now,
				Type = type,
				Doc = doc
			});
			queueOutSemaphore.Release();
		}
		return true;
	}

	public void Stop(StopMethod stopMethod = StopMethod.ImmediateStop)
	{
		StopMethodRequested = stopMethod;
		if (consumerCanceller != null)
		{
			consumerCanceller.Cancel();
		}
	}

	private LogEntry DequeueLogEntry()
	{
		lock (logQueue)
		{
			if (queueDepth == 0)
			{
				return null;
			}
			LogEntry result = logQueue.Dequeue();
			queueInSemaphore.Release();
			return result;
		}
	}

	private LogEntry[] DequeueAllLogEntries()
	{
		lock (logQueue)
		{
			LogEntry[] array = logQueue.ToArray();
			if (array.Length > 0)
			{
				logQueue.Clear();
				queueInSemaphore.Release(array.Length);
			}
			return array;
		}
	}

	private void LogQueueConsumer()
	{
		try
		{
			while (!consumerCanceller.IsCancellationRequested || (StopMethodRequested != StopMethod.ImmediateStop && logQueue.Count != 0))
			{
				try
				{
					queueOutSemaphore.Wait(consumerCanceller.Token);
				}
				catch (OperationCanceledException)
				{
					if (StopMethodRequested == StopMethod.ImmediateStop)
					{
						break;
					}
				}
				LogEntry[] array = DequeueAllLogEntries();
				foreach (LogEntry logEntry in array)
				{
					if (StopMethodRequested == StopMethod.ImmediateStop && consumerCanceller.IsCancellationRequested)
					{
						break;
					}
					try
					{
						entryWriter(logEntry.Type, logEntry.Doc);
					}
					catch
					{
					}
				}
			}
		}
		finally
		{
			LogQueueConsumerCleanUp(consumerCanceller.IsCancellationRequested);
		}
	}

	private void LogQueueConsumerCleanUp(bool intentionalExit)
	{
		consumerThread = null;
		IsDone.Set();
		if (intentionalExit)
		{
			logQueue.Clear();
		}
	}

	private bool ForceRestart()
	{
		if (consumerThread != null && consumerThread.ThreadState == ThreadState.Running)
		{
			consumerThread.Abort();
			consumerThread = null;
			IsDone.Set();
		}
		Start();
		return true;
	}
}
