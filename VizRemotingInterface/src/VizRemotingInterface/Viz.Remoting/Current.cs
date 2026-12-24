using System;

namespace Viz.Remoting;

public abstract class Current : MarshalByRefObject
{
	public abstract Scene Scene { get; }

	public abstract Container Container { get; }
}
