using System;
using System.Collections;
using System.Collections.Generic;
using TWC.Util.Logging;

namespace TWC.Util.JobProcessor.Jobs;

public class CompositeJob : AbstractJob, IList<IJob>, ICollection<IJob>, IEnumerable<IJob>, IList, ICollection, IEnumerable
{
	private readonly List<IJob> jobs = new List<IJob>();

	public IJob this[int index]
	{
		get
		{
			return jobs[index];
		}
		set
		{
			jobs[index] = value;
		}
	}

	public int Count => jobs.Count;

	public bool IsReadOnly => false;

	public bool IsFixedSize => false;

	object IList.this[int index]
	{
		get
		{
			return jobs[index];
		}
		set
		{
			jobs[index] = value as IJob;
		}
	}

	public bool IsSynchronized => false;

	public object SyncRoot => jobs;

	public override void Init(JobContext context)
	{
		base.Init(context);
		SetAttribute("WorkRequest", context.WorkRequest);
	}

	public override void Run(JobContext context)
	{
		base.Run(context);
		int num = 1;
		int count = jobs.Count;
		foreach (IJob job in jobs)
		{
			Log.Info("running job {0} step {1} of {2} [{3}]", Name, num, count, job.Describe());
			job.Run(context);
			num++;
		}
	}

	public int IndexOf(IJob item)
	{
		return jobs.IndexOf(item);
	}

	public void Insert(int index, IJob item)
	{
		jobs.Insert(index, item);
	}

	public void RemoveAt(int index)
	{
		jobs.RemoveAt(index);
	}

	public void Add(IJob item)
	{
		jobs.Add(item);
	}

	public void Clear()
	{
		jobs.Clear();
	}

	public bool Contains(IJob item)
	{
		return jobs.Contains(item);
	}

	public void CopyTo(IJob[] array, int arrayIndex)
	{
		jobs.CopyTo(array, arrayIndex);
	}

	public bool Remove(IJob item)
	{
		return jobs.Remove(item);
	}

	public IEnumerator<IJob> GetEnumerator()
	{
		return jobs.GetEnumerator();
	}

	IEnumerator IEnumerable.GetEnumerator()
	{
		return jobs.GetEnumerator();
	}

	public int Add(object value)
	{
		IJob item = value as IJob;
		jobs.Add(item);
		return jobs.IndexOf(item);
	}

	public bool Contains(object value)
	{
		return jobs.Contains(value as IJob);
	}

	public int IndexOf(object value)
	{
		return jobs.IndexOf(value as IJob);
	}

	public void Insert(int index, object value)
	{
		jobs.Insert(index, value as IJob);
	}

	public void Remove(object value)
	{
		jobs.Remove(value as IJob);
	}

	public void CopyTo(Array array, int index)
	{
		object[] array2 = jobs.ToArray();
		array2.CopyTo(array, index);
	}
}
