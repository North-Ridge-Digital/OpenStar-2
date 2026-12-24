using System;
using System.Collections.Generic;
using System.Text;

namespace TWC.Util.JobProcessor.Jobs;

public abstract class AbstractJob : Disposable, IJob, IDisposable
{
	private string name;

	private readonly Dictionary<string, string> attribs = new Dictionary<string, string>();

	public virtual ulong Id { get; set; }

	public virtual string Name
	{
		get
		{
			return name;
		}
		set
		{
			name = value;
		}
	}

	public virtual IEnumerable<KeyValuePair<string, string>> Attributes => attribs;

	public bool Running { get; set; }

	protected AbstractJob()
	{
		Running = false;
		name = GetType().Name;
	}

	public virtual void Init(JobContext context)
	{
	}

	public virtual void Run(JobContext context)
	{
	}

	public virtual string Describe()
	{
		return $"{Name}({BuildAttribString()})";
	}

	protected void SetAttribute(KeyValuePair<string, string> attrib)
	{
		SetAttribute(attrib.Key, attrib.Value);
	}

	protected void SetAttribute(string key, object val)
	{
		SetAttribute(key, val.ToString());
	}

	protected void SetAttribute(string key, string val)
	{
		if (val == null)
		{
			attribs.Remove(key);
		}
		else
		{
			attribs[key] = val;
		}
	}

	private string BuildAttribString()
	{
		int num = 0;
		StringBuilder stringBuilder = new StringBuilder();
		foreach (KeyValuePair<string, string> attrib in attribs)
		{
			if (num > 0)
			{
				stringBuilder.Append(", ");
			}
			stringBuilder.Append($"{attrib.Key}={attrib.Value}");
			num++;
		}
		return stringBuilder.ToString();
	}
}
