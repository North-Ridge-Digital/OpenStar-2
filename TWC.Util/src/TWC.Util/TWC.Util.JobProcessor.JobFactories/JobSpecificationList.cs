using System;
using System.Collections;
using System.Collections.Generic;

namespace TWC.Util.JobProcessor.JobFactories;

public sealed class JobSpecificationList : IList<JobSpecification>, ICollection<JobSpecification>, IEnumerable<JobSpecification>, IList, ICollection, IEnumerable
{
	private readonly List<JobSpecification> jobs = new List<JobSpecification>();

	public JobSpecification this[int index]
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
			jobs[index] = value as JobSpecification;
		}
	}

	public bool IsSynchronized => false;

	public object SyncRoot => jobs;

	public int IndexOf(JobSpecification item)
	{
		return jobs.IndexOf(item);
	}

	public void Insert(int index, JobSpecification item)
	{
		jobs.Insert(index, item);
	}

	public void RemoveAt(int index)
	{
		jobs.RemoveAt(index);
	}

	public void Add(JobSpecification item)
	{
		jobs.Add(item);
	}

	public void Clear()
	{
		jobs.Clear();
	}

	public bool Contains(JobSpecification item)
	{
		return jobs.Contains(item);
	}

	public void CopyTo(JobSpecification[] array, int arrayIndex)
	{
		jobs.CopyTo(array, arrayIndex);
	}

	public bool Remove(JobSpecification item)
	{
		return jobs.Remove(item);
	}

	public IEnumerator<JobSpecification> GetEnumerator()
	{
		return jobs.GetEnumerator();
	}

	IEnumerator IEnumerable.GetEnumerator()
	{
		return jobs.GetEnumerator();
	}

	public int Add(object value)
	{
		JobSpecification item = value as JobSpecification;
		jobs.Add(item);
		return jobs.IndexOf(item);
	}

	public bool Contains(object value)
	{
		return jobs.Contains(value as JobSpecification);
	}

	public int IndexOf(object value)
	{
		return jobs.IndexOf(value as JobSpecification);
	}

	public void Insert(int index, object value)
	{
		jobs.Insert(index, value as JobSpecification);
	}

	public void Remove(object value)
	{
		jobs.Remove(value as JobSpecification);
	}

	public void CopyTo(Array array, int index)
	{
		object[] array2 = jobs.ToArray();
		array2.CopyTo(array, index);
	}
}
