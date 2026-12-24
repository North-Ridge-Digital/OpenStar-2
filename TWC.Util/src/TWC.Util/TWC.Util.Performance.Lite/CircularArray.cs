using System;
using System.Collections;
using System.Collections.Generic;

namespace TWC.Util.Performance.Lite;

public class CircularArray<T> : IEnumerable<T>, IEnumerable, IEnumerator<T>, IDisposable, IEnumerator
{
	protected T[] array;

	protected uint loadingIdx;

	protected bool isFull;

	protected uint? currIdx;

	public T Current
	{
		get
		{
			if (!currIdx.HasValue)
			{
				throw new InvalidOperationException("Enumerator has not been initialized");
			}
			return array[currIdx.Value];
		}
	}

	object IEnumerator.Current => Current;

	public int Length => array.Length;

	public int Count
	{
		get
		{
			if (!isFull)
			{
				return (int)loadingIdx;
			}
			return array.Length;
		}
	}

	public bool IsFull => isFull;

	public T LeastRecent
	{
		get
		{
			if (Count == 0)
			{
				throw new InvalidOperationException("Array is empty");
			}
			return array[isFull ? loadingIdx : 0];
		}
	}

	public T MostRecent
	{
		get
		{
			if (Count == 0)
			{
				throw new InvalidOperationException("Array is empty");
			}
			return array[DecrementIndex(loadingIdx)];
		}
	}

	public CircularArray(uint length)
	{
		array = new T[length];
		Clear();
		Reset();
	}

	public IEnumerator<T> GetEnumerator()
	{
		Reset();
		return this;
	}

	IEnumerator IEnumerable.GetEnumerator()
	{
		Reset();
		return this;
	}

	public void Dispose()
	{
	}

	public bool MoveNext()
	{
		bool result = false;
		if (currIdx.HasValue)
		{
			currIdx = IncrementIndex(currIdx.Value);
			result = currIdx != loadingIdx;
		}
		else if (Count > 0)
		{
			currIdx = (isFull ? loadingIdx : 0u);
			result = true;
		}
		return result;
	}

	public void Reset()
	{
		currIdx = null;
	}

	public void Add(T elem)
	{
		array[loadingIdx] = elem;
		loadingIdx = IncrementIndex(loadingIdx);
		if (!isFull && loadingIdx == 0)
		{
			isFull = true;
		}
	}

	public void Clear()
	{
		loadingIdx = 0u;
		isFull = false;
		array.Initialize();
	}

	public void SetAll(T val)
	{
		Clear();
		Reset();
		while (!isFull)
		{
			Add(val);
		}
	}

	private uint IncrementIndex(uint index)
	{
		return (uint)((index + 1) % array.Length);
	}

	private uint DecrementIndex(uint index)
	{
		return (uint)((index + array.Length - 1) % array.Length);
	}
}
