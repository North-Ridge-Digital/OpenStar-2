using System;

namespace TWC.Util.Configuration;

[AttributeUsage(AttributeTargets.Method, AllowMultiple = false, Inherited = true)]
public class CfgInstanceProviderAttribute : Attribute
{
	private string desc;

	private string details;

	public string Description
	{
		get
		{
			return desc;
		}
		set
		{
			desc = value;
		}
	}

	public string Details
	{
		get
		{
			return details;
		}
		set
		{
			details = value;
		}
	}

	public CfgInstanceProviderAttribute(string description)
		: this(description, null)
	{
	}

	public CfgInstanceProviderAttribute(string description, string details)
	{
		desc = description;
		this.details = details;
	}
}
