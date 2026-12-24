using System;
using System.Collections.Generic;
using System.Linq;
using System.Threading;
using System.Threading.Tasks;
using TWC.Util.Logging;
using TWC.Util.Task;

namespace TWC.Util.JobProcessor;

public sealed class JobRunner : AbstractTask
{
	private const string DefaultGroupName = "__QGROUP_DEFAULT__";

	private const string GroupNameParam = "__QGROUP__";

	private readonly bool useQGrouping;

	private readonly string logHeader;

	private LinkedList<JobContext> jobs = new LinkedList<JobContext>();

	private readonly Dictionary<ulong, JobContext> parallelJobs = new Dictionary<ulong, JobContext>();

	private readonly object lockObj = new object();

	private Thread thread;

	public ThreadPriority Priority { get; set; }

	public JobRunner(string name, bool useQGrouping = false)
	{
		Priority = ThreadPriority.Normal;
		base.Name = name;
		this.useQGrouping = useQGrouping;
		SetDetails($"JobRunner({base.Name})");
		base.Description = $"running jobs from queue: {base.Name}";
		logHeader = $"queue {base.Name}: ";
	}

	public override void Start()
	{
		base.Start();
		thread = new Thread(ThreadProc)
		{
			Priority = Priority,
			Name = base.Name
		};
		thread.Start();
	}

	public override void Stop()
	{
		Release();
	}

	public void Enqueue(JobContext jinfo)
	{
		jinfo.CompletedSignal = null;
		Enqueue_(jinfo);
	}

	public void EnqueueAndWait(JobContext jinfo)
	{
		jinfo.CompletedSignal = new AutoResetEvent(initialState: false);
		Enqueue_(jinfo);
		jinfo.CompletedSignal.WaitOne();
	}

	public void RemoveAll(Predicate<JobContext> match)
	{
		lock (lockObj)
		{
			List<JobContext> list = jobs.Where((JobContext e) => !e.Running && match(e)).ToList();
			list.AddRange(parallelJobs.Values.Where((JobContext e) => !e.Running && match(e)));
			jobs = new LinkedList<JobContext>(jobs.Except(list));
			foreach (JobContext item in list)
			{
				item.Job.Dispose();
				WriteLog(Log.EntryType.Info, "removed {0}", item.Description);
			}
		}
	}

	public List<JobContext> GetJobs()
	{
		lock (lockObj)
		{
			List<JobContext> list = new List<JobContext>(jobs);
			list.AddRange(parallelJobs.Values);
			return list;
		}
	}

	private void Enqueue_(JobContext jinfo)
	{
		lock (lockObj)
		{
			jinfo.Running = false;
			if (!jinfo.IsParallel)
			{
				LinkedListNode<JobContext> linkedListNode = FindInsertionPoint(jinfo);
				if (linkedListNode == null)
				{
					jobs.AddLast(jinfo);
				}
				else
				{
					jobs.AddBefore(linkedListNode, jinfo);
				}
				Monitor.Pulse(lockObj);
			}
			else
			{
				parallelJobs.Add(jinfo.Id, jinfo);
				System.Threading.Tasks.Task.Factory.StartNew(delegate
				{
					RunParallelJob(jinfo);
				});
			}
			WriteLog(Log.EntryType.Debug, "enqueued {0}", jinfo.Description);
		}
	}

	private void Release()
	{
		base.Stop();
		lock (lockObj)
		{
			Monitor.Pulse(lockObj);
		}
	}

	private bool WaitForJob()
	{
		lock (lockObj)
		{
			while (!base.IsStopCalled && jobs.Count == 0)
			{
				Monitor.Wait(lockObj);
			}
			return !base.IsStopCalled;
		}
	}

	private static void ReleaseJob(JobContext jinfo)
	{
		jinfo.Running = false;
		jinfo.Job.Dispose();
		if (jinfo.CompletedSignal != null)
		{
			jinfo.CompletedSignal.Set();
		}
	}

	private void ThreadProc()
	{
		SignalStart();
		while (WaitForJob())
		{
			JobContext value = jobs.First.Value;
			jobs.First.Value.Running = true;
			RunJob(value);
		}
		SignalStop();
	}

	private void RunJob(JobContext jinfo)
	{
		try
		{
			if (!jinfo.IsParallel)
			{
				WriteLog(Log.EntryType.Debug, "running {0}...", jinfo.Description);
				jinfo.Job.Run(jinfo);
				WriteLog(Log.EntryType.Info, "completed {0}", jinfo.Description);
				GC.Collect();
			}
			else
			{
				WriteLog(Log.EntryType.Error, "Parallel Job {0} SHOULD NOT be in Queue !", jinfo.Description);
			}
		}
		catch (Exception ex)
		{
			LogJobError(jinfo, ex);
		}
		finally
		{
			lock (lockObj)
			{
				jobs.RemoveFirst();
			}
			ReleaseJob(jinfo);
		}
	}

	private void RunParallelJob(JobContext jinfo)
	{
		try
		{
			WriteLog(Log.EntryType.Info, "running parallel {0}...", jinfo.Description);
			jinfo.Running = true;
			jinfo.Job.Run(jinfo);
			WriteLog(Log.EntryType.Info, "completed parallel {0}", jinfo.Description);
		}
		catch (Exception ex)
		{
			LogJobError(jinfo, ex);
		}
		finally
		{
			lock (lockObj)
			{
				if (parallelJobs.ContainsKey(jinfo.Id))
				{
					parallelJobs.Remove(jinfo.Id);
				}
			}
			ReleaseJob(jinfo);
		}
	}

	private static string GroupNameFor(JobContext ctx)
	{
		if (!ctx.Parameters.TryGetValue("__QGROUP__", out var value))
		{
			return "__QGROUP_DEFAULT__";
		}
		return value;
	}

	private LinkedListNode<JobContext> FindInsertionPoint(JobContext context)
	{
		if (!useQGrouping)
		{
			return null;
		}
		if (jobs.Count == 0)
		{
			return null;
		}
		bool flag = false;
		string text = GroupNameFor(context);
		for (LinkedListNode<JobContext> linkedListNode = jobs.First; linkedListNode != null; linkedListNode = linkedListNode.Next)
		{
			if (text == GroupNameFor(linkedListNode.Value))
			{
				flag = true;
			}
			else if (flag)
			{
				return linkedListNode;
			}
		}
		return null;
	}

	private void LogJobError(JobContext jinfo, Exception ex)
	{
		string text = jinfo.Description;
		WriteLog(Log.EntryType.Error, "\nerror processing {0}:\n{1}\n", text, ex.Message);
		WriteLog(Log.EntryType.Error, "error processing {0}:\n{1}", text, ex);
	}

	private void WriteLog(Log.EntryType type, string format, params object[] args)
	{
		Log.Write(type, $"{logHeader}{format}", args);
	}
}
