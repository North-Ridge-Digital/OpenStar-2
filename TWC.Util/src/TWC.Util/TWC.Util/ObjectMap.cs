using System.Collections.Generic;
using TWC.Util.Logging;

namespace TWC.Util;

public static class ObjectMap
{
	private static Dictionary<string, object> map = new Dictionary<string, object>();

	public static void Add(string name, object o)
	{
		lock (map)
		{
			map[name] = o;
		}
	}

	public static object Lookup(string name)
	{
		lock (map)
		{
			try
			{
				return map[name];
			}
			catch (KeyNotFoundException ex)
			{
				Log.Error("Exception: {0} looking for key {1}", ex.ToString(), name);
				throw;
			}
		}
	}
}
