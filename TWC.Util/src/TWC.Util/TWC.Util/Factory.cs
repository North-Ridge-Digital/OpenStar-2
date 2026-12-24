using System;

namespace TWC.Util;

public class Factory
{
	private readonly object[] _arguments;

	private readonly Type _type;

	public Factory(Type type)
		: this(type, new object[0])
	{
		_type = type;
	}

	public Factory(Type type, object[] arguments)
	{
		_arguments = arguments;
		_type = type;
	}

	public object Create()
	{
		return Activator.CreateInstance(_type, _arguments);
	}
}
