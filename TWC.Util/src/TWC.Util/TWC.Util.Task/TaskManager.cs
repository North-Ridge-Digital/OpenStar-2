using System;
using System.Collections.Generic;
using System.Linq;
using System.Threading;
using TWC.Util.Logging;

namespace TWC.Util.Task;

public class TaskManager : IDescribable
{
	private const string details = "TaskManager()";

	private readonly List<ITask> tasks = new List<ITask>();

	private readonly ManualResetEvent stop = new ManualResetEvent(initialState: true);

	private bool stopped;

	public string Name { get; set; }

	public string Description { get; set; }

	public string Details => "TaskManager()";

	public List<ITask> Tasks
	{
		get
		{
			lock (tasks)
			{
				return tasks.ToList();
			}
		}
	}

	public TaskManager()
	{
		Description = "TaskManager instance";
		Name = "";
	}

	public void Wait()
	{
		stop.WaitOne();
	}

	public void StartTask(ITask t)
	{
		lock (tasks)
		{
			if (!stopped)
			{
				Log.Debug("TaskManager {0} starting task: {1} [{2}] [{3}]", Name, t.Name, t.Details, t.Description);
				if (tasks.Contains(t))
				{
					throw new ArgumentException("Task already managed");
				}
				tasks.Add(t);
				stop.Reset();
				t.Stopped += TaskStopped;
				t.Start();
			}
		}
	}

	public void StopTask(ITask t)
	{
		lock (tasks)
		{
			if (!tasks.Contains(t))
			{
				throw new ArgumentException("Task not currently managed by this instance");
			}
		}
		t.Stop();
	}

	public void StopAllTasks()
	{
		List<ITask> list;
		lock (tasks)
		{
			list = new List<ITask>(tasks);
			stopped = true;
		}
		foreach (ITask item in list)
		{
			item.Stop();
		}
	}

	private void TaskStopped(ITask t)
	{
		Log.Debug("TaskManager {0} task {1} stopped (removing from task list) [{2}] [{3}]", Name, t.Name, t.Details, t.Description);
		lock (tasks)
		{
			tasks.Remove(t);
			if (t is IDisposable)
			{
				(t as IDisposable).Dispose();
			}
			if (tasks.Count == 0)
			{
				stop.Set();
			}
		}
	}
}
