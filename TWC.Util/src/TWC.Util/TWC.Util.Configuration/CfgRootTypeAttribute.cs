using System;

namespace TWC.Util.Configuration;

[AttributeUsage(AttributeTargets.Method, AllowMultiple = false, Inherited = true)]
public class CfgRootTypeAttribute : Attribute
{
	private Type type;

	public Type Type
	{
		get
		{
			return type;
		}
		set
		{
			type = value;
		}
	}

	public CfgRootTypeAttribute(Type type)
	{
		this.type = type;
	}
}
