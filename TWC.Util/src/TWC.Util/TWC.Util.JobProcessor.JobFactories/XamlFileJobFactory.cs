using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.IO;
using System.Text;
using System.Threading;
using System.Windows.Markup;
using TWC.Util.Logging;

namespace TWC.Util.JobProcessor.JobFactories;

public sealed class XamlFileJobFactory : IJobFactory
{
	private readonly FileObjectCache<byte[]> xamlCache;

	public string Directory { get; set; }

	public XamlFileJobFactory()
	{
		xamlCache = null;
	}

	public XamlFileJobFactory(string dir)
	{
		Directory = dir;
		xamlCache = new FileObjectCache<byte[]>((string key) => Encoding.ASCII.GetBytes(File.ReadAllText(key)));
	}

	public IEnumerable<JobSpecification> Make(string workRequest)
	{
		string text = $"{Directory}\\{workRequest}.xaml";
		if (File.Exists(text))
		{
			object obj = XamlLoaderWithRetries(xamlCache.Get(text), 4);
			if (obj is JobSpecification)
			{
				JobSpecification jobSpecification = obj as JobSpecification;
				return new JobSpecification[1] { jobSpecification };
			}
			if (obj is JobSpecificationList)
			{
				return obj as JobSpecificationList;
			}
			Log.Error("XamlFileJobFactory: invalid xaml job file; it specifies object of type {0}", obj.GetType());
		}
		return null;
	}

	private static object XamlLoaderWithRetries(byte[] bytes, int maxRetries)
	{
		int num = 0;
		Random random = new Random();
		while (true)
		{
			try
			{
				return XamlReader.Load(new MemoryStream(bytes));
			}
			catch (Win32Exception ex)
			{
				num++;
				Log.Error("Received Win32Exception with Error Code: {0} / {1} [{2}]. Will retry {3} more times;", ex.NativeErrorCode, ex.ErrorCode, ex.Message, maxRetries - num);
				Thread.Sleep(random.Next(500, 1000));
				if (num >= maxRetries)
				{
					throw new Exception($"Failed to load object using XamlReader.Load(). {num} attempts made", ex);
				}
			}
		}
	}
}
