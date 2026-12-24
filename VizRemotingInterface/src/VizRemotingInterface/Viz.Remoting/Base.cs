using System;

namespace Viz.Remoting;

public abstract class Base : MarshalByRefObject
{
	public abstract int Id { get; }

	public abstract bool Valid { get; }
}
