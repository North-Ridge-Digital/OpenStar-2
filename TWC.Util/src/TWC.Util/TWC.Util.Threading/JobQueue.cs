using System.Collections.Generic;
using System.Threading;

namespace TWC.Util.Threading;

public class JobQueue<T> where T : class
{
	private abstract class JobRunner
	{
		public abstract void Run(T job);
	}

	private class AsyncJobRunner : JobRunner
	{
		private AsyncCallback callback;

		public AsyncJobRunner(AsyncCallback callback)
		{
			this.callback = callback;
		}

		public override void Run(T job)
		{
			ThreadPool.QueueUserWorkItem(RunCallback, job);
		}

		private void RunCallback(object state)
		{
			T job = (T)state;
			callback(job);
		}
	}

	private class SyncJobRunner : JobRunner
	{
		private AutoResetEvent are = new AutoResetEvent(initialState: false);

		private T job;

		public override void Run(T job)
		{
			this.job = job;
			are.Set();
		}

		public T WaitForJob()
		{
			are.WaitOne();
			return job;
		}
	}

	public delegate void AsyncCallback(T job);

	private bool released;

	private Queue<T> jobQueue = new Queue<T>();

	private List<JobRunner> jobRunners = new List<JobRunner>();

	public int Length => jobQueue.Count;

	public virtual void Enqueue(T job)
	{
		lock (jobQueue)
		{
			jobQueue.Enqueue(job);
		}
		ProcessOne();
	}

	public virtual T[] DequeueAll()
	{
		T[] array = null;
		lock (jobQueue)
		{
			array = jobQueue.ToArray();
			jobQueue.Clear();
			return array;
		}
	}

	public virtual T Dequeue()
	{
		SyncJobRunner syncJobRunner = new SyncJobRunner();
		lock (jobRunners)
		{
			if (released)
			{
				return null;
			}
			jobRunners.Add(syncJobRunner);
		}
		ProcessOne();
		return syncJobRunner.WaitForJob();
	}

	public virtual List<T> GetJobs()
	{
		lock (jobQueue)
		{
			return new List<T>(jobQueue);
		}
	}

	public virtual object DequeueAsync(AsyncCallback callback)
	{
		AsyncJobRunner asyncJobRunner = new AsyncJobRunner(callback);
		lock (jobRunners)
		{
			if (released)
			{
				asyncJobRunner.Run(null);
			}
			else
			{
				jobRunners.Add(asyncJobRunner);
			}
		}
		ProcessOne();
		return asyncJobRunner;
	}

	public void CancelCallback(object ticket)
	{
		JobRunner item = (JobRunner)ticket;
		lock (jobRunners)
		{
			jobRunners.Remove(item);
		}
	}

	public void Release()
	{
		lock (jobRunners)
		{
			released = true;
			while (jobRunners.Count > 0)
			{
				JobRunner jobRunner = jobRunners[0];
				jobRunners.RemoveAt(0);
				jobRunner.Run(null);
			}
		}
	}

	private void ProcessOne()
	{
		T job = null;
		JobRunner jobRunner = null;
		lock (jobRunners)
		{
			if (!released)
			{
				lock (jobQueue)
				{
					if (jobRunners.Count > 0 && jobQueue.Count > 0)
					{
						jobRunner = jobRunners[0];
						jobRunners.RemoveAt(0);
						job = jobQueue.Dequeue();
					}
				}
			}
			else if (jobRunners.Count > 0)
			{
				jobRunner = jobRunners[0];
				jobRunners.RemoveAt(0);
			}
		}
		jobRunner?.Run(job);
	}
}
