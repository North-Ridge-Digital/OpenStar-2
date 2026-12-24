using System.Collections.Generic;

namespace Viz.Remoting;

public abstract class Function : Base
{
	public abstract string Type { get; }

	public abstract IEnumerable<string> ParameterNames { get; }

	public abstract bool Get(PluginParameter param);

	public abstract bool Set(PluginParameter param);

	public abstract object Get(string param);

	public abstract bool Set(string param, object value);
}
