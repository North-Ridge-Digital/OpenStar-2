using System;

namespace Viz.Remoting;

public abstract class PluginParameter : MarshalByRefObject
{
	public abstract object Value { get; set; }
}
