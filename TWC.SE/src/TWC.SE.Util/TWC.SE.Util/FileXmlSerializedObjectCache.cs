using System.IO;
using TWC.Util;

namespace TWC.SE.Util;

public sealed class FileXmlSerializedObjectCache<TObj> where TObj : class
{
	private string xsdFile;

	private FileObjectCache<TObj> objectCache;

	public int Count => objectCache.Count;

	public FileXmlSerializedObjectCache()
		: this((string)null, alwaysCheckExpired: true)
	{
	}

	public FileXmlSerializedObjectCache(bool alwaysCheckExpired)
		: this((string)null, alwaysCheckExpired)
	{
	}

	public FileXmlSerializedObjectCache(string xsdFile)
		: this(xsdFile, alwaysCheckExpired: true)
	{
	}

	public FileXmlSerializedObjectCache(string xsdFile, bool alwaysCheckExpired)
	{
		this.xsdFile = xsdFile;
		objectCache = new FileObjectCache<TObj>(Loader);
	}

	public void Clear()
	{
		objectCache.Clear();
	}

	public bool ContainsKey(string fname)
	{
		return objectCache.ContainsKey(fname);
	}

	public TObj Get(string fname)
	{
		return objectCache.Get(fname);
	}

	public void Remove(string fname)
	{
		objectCache.Remove(fname);
	}

	public void SetDirty(string fname)
	{
		objectCache.SetDirty(fname);
	}

	public void SetAllDirty()
	{
		objectCache.SetAllDirty();
	}

	private TObj Loader(string fname)
	{
		if (!File.Exists(fname))
		{
			return null;
		}
		if (string.IsNullOrEmpty(xsdFile))
		{
			return SETools.DeserializeObject<TObj>(fname);
		}
		return SETools.DeserializeObject<TObj>(fname, xsdFile);
	}
}
