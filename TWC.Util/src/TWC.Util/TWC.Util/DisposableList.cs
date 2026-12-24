using System;
using System.Collections.Generic;

namespace TWC.Util;

public class DisposableList<T> : List<T>, IDisposable where T : IDisposable
{
	public DisposableList()
	{
	}

	public DisposableList(IEnumerable<T> ienum)
		: base(ienum)
	{
	}

	public DisposableList(int capacity)
		: base(capacity)
	{
	}

	public new bool Remove(T item)
	{
		item.Dispose();
		return base.Remove(item);
	}

	public new int RemoveAll(Predicate<T> match)
	{
		List<T> list = new List<T>();
		using (Enumerator enumerator = GetEnumerator())
		{
			while (enumerator.MoveNext())
			{
				T current = enumerator.Current;
				if (match(current))
				{
					current.Dispose();
					list.Add(current);
				}
			}
		}
		foreach (T item in list)
		{
			base.Remove(item);
		}
		return list.Count;
	}

	public new void RemoveAt(int idx)
	{
		base[idx].Dispose();
		base.RemoveAt(idx);
	}

	public new void RemoveRange(int idx, int count)
	{
		if (idx < 0 || count < 0)
		{
			throw new ArgumentOutOfRangeException("index or count is less than zero");
		}
		if (idx >= base.Count || idx + count - 1 > base.Count)
		{
			throw new ArgumentException("invalid range");
		}
		int num = idx + count;
		for (int i = idx; i < num; i++)
		{
			base[i].Dispose();
		}
		base.RemoveRange(idx, count);
	}

	public new void Clear()
	{
		using (Enumerator enumerator = GetEnumerator())
		{
			while (enumerator.MoveNext())
			{
				T current = enumerator.Current;
				current.Dispose();
			}
		}
		base.Clear();
	}

	public void Dispose()
	{
		Clear();
	}
}
