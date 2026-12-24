using System;
using System.Collections.Generic;
using System.IO;
using System.Xml.Serialization;
using TWC.Util.Logging;

namespace TWC.Util;

public class DataTableList<T> : DataTable
{
	public class Entry
	{
		public T Value = default(T);
	}

	private List<T> listOfEntries = new List<T>();

	public T this[int index]
	{
		get
		{
			lock (listOfEntries)
			{
				return listOfEntries[index];
			}
		}
	}

	public DataTableList(string path)
		: this(path, (string)null)
	{
	}

	public DataTableList(string path, string uri)
	{
		hasXsl = false;
		if (uri != null)
		{
			uriPath = Toolbox.GetFilePath(uri);
			hasXsl = true;
		}
		fullPathname = Toolbox.GetFilePath(path);
		Stream stream = null;
		try
		{
			stream = CreateDataStream();
			LoadData(stream);
		}
		catch (Exception ex)
		{
			Log.Debug(ex);
			Log.Error("DataTableList Exception: {0}.", ex.Message);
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
			Log.Debug(ex);
			Log.Warning("DataTableList Exception: {0}.", ex.Message);
			listOfEntries.Clear();
		}
		finally
		{
			stream?.Close();
		}
	}

	public bool Contains(T value)
	{
		lock (listOfEntries)
		{
			return listOfEntries.Contains(value);
		}
	}

	public List<T> GetList()
	{
		lock (listOfEntries)
		{
			return new List<T>(listOfEntries);
		}
	}

	public override int Count()
	{
		lock (listOfEntries)
		{
			return listOfEntries.Count;
		}
	}

	private static List<Entry> Deserialize(Stream stream)
	{
		stream.Position = 0L;
		XmlSerializer xmlSerializer = new XmlSerializer(typeof(List<Entry>));
		return (List<Entry>)xmlSerializer.Deserialize(stream);
	}

	private void LoadData(Stream s)
	{
		lock (listOfEntries)
		{
			try
			{
				listOfEntries.Clear();
				List<Entry> list = Deserialize(s);
				foreach (Entry item in list)
				{
					listOfEntries.Add(item.Value);
				}
				Log.Info($"A new data table list has been loaded for {fullPathname}.");
			}
			catch (Exception e)
			{
				Log.Debug(e);
				listOfEntries.Clear();
				Log.Warning($"Failed to load data table list for {fullPathname}.");
			}
		}
	}
}
