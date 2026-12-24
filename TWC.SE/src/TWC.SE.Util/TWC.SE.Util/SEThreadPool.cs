using System;
using System.Collections.Generic;
using System.Threading;
using TWC.Util;

namespace TWC.SE.Util;

public class SEThreadPool : Disposable
{
	public delegate void Processor(object data);

	private class WorkReq
	{
		private Processor worker;

		private object data;

		public Processor Worker
		{
			get
			{
				return worker;
			}
			set
			{
				worker = value;
			}
		}

		public object Data
		{
			get
			{
				return data;
			}
			set
			{
				data = value;
			}
		}

		public WorkReq(Processor worker, object data)
		{
			this.worker = worker;
			this.data = data;
		}
	}

	private int maxActive;

	private bool waitCalled;

	private Thread[] threads;

	private Semaphore semaphore = new Semaphore(0, int.MaxValue);

	private Queue<WorkReq> queue = new Queue<WorkReq>();

	private List<Exception> exceptions = new List<Exception>();

	public SEThreadPool(int maxActive)
	{
		this.maxActive = maxActive;
		threads = new Thread[maxActive];
		for (int i = 0; i < maxActive; i++)
		{
			threads[i] = new Thread(Runner);
			threads[i].Start();
		}
	}

	public void Add(Processor p, object data)
	{
		lock (queue)
		{
			queue.Enqueue(new WorkReq(p, data));
		}
		semaphore.Release();
	}

	public void Wait()
	{
		waitCalled = true;
		semaphore.Release(maxActive);
		Thread[] array = threads;
		foreach (Thread thread in array)
		{
			thread.Join();
		}
		if (exceptions.Count > 0)
		{
			Exception ex = new Exception("SEThread Pool Exception");
			for (int j = 0; j < exceptions.Count; j++)
			{
				ex.Data.Add(j, exceptions[j]);
			}
			throw ex;
		}
	}

	protected override void DisposeManaged()
	{
		base.DisposeManaged();
		if (!waitCalled)
		{
			Wait();
		}
	}

	private void Runner()
	{
		try
		{
			while (semaphore.WaitOne())
			{
				WorkReq workReq;
				lock (queue)
				{
					try
					{
						workReq = queue.Dequeue();
					}
					catch (InvalidOperationException)
					{
						break;
					}
				}
				try
				{
					workReq.Worker(workReq.Data);
				}
				catch (Exception item)
				{
					lock (exceptions)
					{
						exceptions.Add(item);
					}
				}
			}
		}
		catch (Exception)
		{
		}
	}
}
