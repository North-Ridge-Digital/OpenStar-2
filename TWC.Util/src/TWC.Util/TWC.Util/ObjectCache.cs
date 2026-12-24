using System;
using System.Collections.Generic;
using System.IO;

namespace TWC.Util;

public class ObjectCache : IDisposable
{
	private Dictionary<string, object> cache = new Dictionary<string, object>();

	private readonly FileSystemWatcher fsw;

	public ObjectCache(string dir, string filter)
	{
		fsw = new FileSystemWatcher(dir, filter);
		fsw.EnableRaisingEvents = true;
		fsw.NotifyFilter = NotifyFilters.LastWrite;
		fsw.Changed += fsw_Changed;
	}

	public void AddItem(string key, object value)
	{
		if (cache.ContainsKey(key))
		{
			cache[key] = value;
		}
		cache.Add(key, value);
	}

	public bool ContainsKey(string key)
	{
		return cache.ContainsKey(key);
	}

	public object GetItem(string key)
	{
		return cache[key];
	}

	private void fsw_Changed(object sender, FileSystemEventArgs e)
	{
		lock (this)
		{
			cache.Remove(e.FullPath);
		}
	}

	public void Dispose()
	{
		fsw.EnableRaisingEvents = false;
		cache = null;
	}
}
