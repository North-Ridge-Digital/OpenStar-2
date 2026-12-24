using System;
using System.Collections.Generic;
using System.IO;
using System.Xml.Serialization;
using TWC.Util.Logging;

namespace TWC.Util;

public class DataTableDictionary<Tkey, Tval> : DataTable
{
	public delegate void ReloadEvent(DataTableDictionary<Tkey, Tval> dt);

	public class Entry
	{
		public Tkey Key = default(Tkey);

		public Tval Value = default(Tval);
	}

	private ReloadEvent callbackDelegate;

	private Dictionary<Tkey, Tval> dict = new Dictionary<Tkey, Tval>();

	public Tval this[Tkey key]
	{
		get
		{
			lock (dict)
			{
				return dict[key];
			}
		}
	}

	public DataTableDictionary(string path)
		: this(path, (ReloadEvent)null, (string)null)
	{
	}

	public DataTableDictionary(string path, string uri)
		: this(path, (ReloadEvent)null, uri)
	{
	}

	public DataTableDictionary(string path, ReloadEvent callbackRoutine)
		: this(path, callbackRoutine, (string)null)
	{
	}

	public DataTableDictionary(string path, ReloadEvent callbackRoutine, string uri)
	{
		hasXsl = false;
		if (uri != null)
		{
			uriPath = Toolbox.GetFilePath(uri);
			hasXsl = true;
		}
		callbackDelegate = callbackRoutine;
		fullPathname = Toolbox.GetFilePath(path);
		Stream stream = null;
		try
		{
			stream = CreateDataStream();
			LoadData(stream);
		}
		catch (Exception ex)
		{
			Log.Error("DataTableDictionary Exception: {0}.", ex.Message);
		}
		finally
		{
			stream?.Close();
		}
	}

	public override void ReLoad()
	{
		Stream stream = null;
		try
		{
			stream = CreateDataStream();
			LoadData(stream);
		}
		catch (Exception ex)
		{
			Log.Warning("DataTableDictionary Exception: {0}.", ex.Message);
			dict.Clear();
		}
		finally
		{
			stream?.Close();
		}
	}

	public bool ContainsKey(Tkey key)
	{
		lock (dict)
		{
			return dict.ContainsKey(key);
		}
	}

	public Dictionary<Tkey, Tval> GetDictionary()
	{
		lock (dict)
		{
			return new Dictionary<Tkey, Tval>(dict);
		}
	}

	public List<Tkey> GetKeys()
	{
		lock (dict)
		{
			return new List<Tkey>(dict.Keys);
		}
	}

	public bool TryGetValue(Tkey key, out Tval value)
	{
		lock (dict)
		{
			return dict.TryGetValue(key, out value);
		}
	}

	public override int Count()
	{
		lock (dict)
		{
			return dict.Count;
		}
	}

	private static List<Entry> Deserialize(Stream stream)
	{
		stream.Position = 0L;
		XmlSerializer xmlSerializer = new XmlSerializer(typeof(List<Entry>));
		return (List<Entry>)xmlSerializer.Deserialize(stream);
	}

	private void LoadData(Stream fs)
	{
		lock (dict)
		{
			int num = 0;
			try
			{
				dict.Clear();
				List<Entry> list = Deserialize(fs);
				foreach (Entry item in list)
				{
					if (dict.ContainsKey(item.Key))
					{
						Log.Error("dict already contains key {0} for input number {1} so SKIPPING", item.Key, num);
					}
					else
					{
						dict.Add(item.Key, item.Value);
					}
					num++;
				}
				Log.Info($"A new data table dictionary has been loaded for {fullPathname}.");
			}
			catch (Exception)
			{
				dict.Clear();
				Log.Warning($"Failed to load data table dictionary for {fullPathname}. Entries loaded = {num}");
			}
		}
		if (callbackDelegate != null)
		{
			callbackDelegate(this);
		}
	}
}
