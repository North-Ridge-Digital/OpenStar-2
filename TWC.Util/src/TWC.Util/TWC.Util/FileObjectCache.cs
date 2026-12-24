using System;
using System.Collections.Concurrent;
using System.Collections.Generic;
using System.IO;
using TWC.Util.Logging;

namespace TWC.Util;

public sealed class FileObjectCache<TObj> where TObj : class
{
	public delegate TObj Loader(string key);

	private sealed class ObjInfo
	{
		public DateTime lastWriteTime;

		public TObj value;

		public bool dirty;
	}

	private ConcurrentDictionary<string, ObjInfo> _itemsConcurrentDictCache = new ConcurrentDictionary<string, ObjInfo>();

	private Loader loader;

	private bool alwaysCheck;

	public int Count => _itemsConcurrentDictCache.Count;

	public Dictionary<string, TObj> Items
	{
		get
		{
			Dictionary<string, TObj> dictionary = new Dictionary<string, TObj>();
			foreach (KeyValuePair<string, ObjInfo> item in _itemsConcurrentDictCache)
			{
				dictionary.Add(item.Key, item.Value.value);
			}
			return dictionary;
		}
	}

	public FileObjectCache(Loader loader)
		: this(loader, alwaysCheckExpired: true)
	{
	}

	public FileObjectCache(Loader loader, bool alwaysCheckExpired)
	{
		this.loader = loader;
		alwaysCheck = alwaysCheckExpired;
	}

	public void Clear()
	{
		foreach (ObjInfo value in _itemsConcurrentDictCache.Values)
		{
			if (value.value is IDisposable disposable)
			{
				disposable.Dispose();
			}
		}
		_itemsConcurrentDictCache.Clear();
	}

	public bool ContainsKey(string key)
	{
		return _itemsConcurrentDictCache.ContainsKey(key);
	}

	private ObjInfo CreateFileObjInfo(string fname)
	{
		FileInfo fileInfo = new FileInfo(fname);
		if (fileInfo.Exists)
		{
			ObjInfo objInfo = new ObjInfo();
			TObj val = loader(fname);
			if (val != null)
			{
				objInfo.lastWriteTime = fileInfo.LastWriteTime;
				objInfo.value = val;
				objInfo.dirty = false;
				return objInfo;
			}
			Log.Debug("null loader for {0}", fname);
		}
		Log.Debug("caching itemsCC - file does not exist {0}", fname);
		throw new ArgumentException("CreateFileObjInfo can not load file");
	}

	public TObj Get(string fname)
	{
		ObjInfo objInfo = null;
		while (true)
		{
			try
			{
				objInfo = _itemsConcurrentDictCache.GetOrAdd(fname, CreateFileObjInfo);
			}
			catch (ArgumentException ex)
			{
				Log.Debug("{0}", ex.Message);
				return null;
			}
			if (!alwaysCheck && !objInfo.dirty)
			{
				return objInfo.value;
			}
			FileInfo fileInfo = new FileInfo(fname);
			if (fileInfo.Exists && !IsExpired(fileInfo, objInfo))
			{
				break;
			}
			Remove(fname);
		}
		objInfo.dirty = false;
		return objInfo.value;
	}

	public void Remove(string key)
	{
		Log.Debug("removing {0} from caching  itemsCC count {1}", key, _itemsConcurrentDictCache.Count);
		ObjInfo value = null;
		if (_itemsConcurrentDictCache.TryRemove(key, out value) && value.value is IDisposable disposable)
		{
			disposable.Dispose();
		}
	}

	public void SetDirty(string fname)
	{
		ObjInfo value = null;
		if (_itemsConcurrentDictCache.TryGetValue(fname, out value))
		{
			value.dirty = true;
		}
	}

	public void SetAllDirty()
	{
		foreach (KeyValuePair<string, ObjInfo> item in _itemsConcurrentDictCache)
		{
			item.Value.dirty = true;
		}
	}

	private bool IsExpired(FileInfo fi, ObjInfo info)
	{
		fi.Refresh();
		return fi.LastWriteTime > info.lastWriteTime;
	}
}
