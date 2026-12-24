using System;

namespace TWC.Util;

public class Describable : MarshalByRefObject, IDescribable
{
	private string name;

	private string description;

	private string details;

	public string Name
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

	public string Description
	{
		get
		{
			return description;
		}
		set
		{
			description = value;
		}
	}

	public string Details => details;

	protected void SetDetails(string details)
	{
		this.details = details;
	}

	protected void SetDetails(string format, params object[] args)
	{
		details = string.Format(format, args);
	}
}
