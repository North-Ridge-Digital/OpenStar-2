using System.Collections.Generic;

namespace TWC.Util;

public sealed class Cache<TKey, TObj> where TObj : class
{
	public delegate TObj Loader(TKey key);

	private Dictionary<TKey, TObj> items = new Dictionary<TKey, TObj>();

	private Loader loader;

	public Dictionary<TKey, TObj> Items => items;

	public Cache(Loader loader)
	{
		this.loader = loader;
	}

	public TObj Get(TKey key)
	{
		if (items.TryGetValue(key, out var value))
		{
			return value;
		}
		value = loader(key);
		if (value != null)
		{
			items[key] = value;
		}
		return value;
	}

	public void Remove(TKey key)
	{
		items.Remove(key);
	}
}
