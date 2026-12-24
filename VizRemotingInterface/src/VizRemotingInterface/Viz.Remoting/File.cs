using System;

namespace Viz.Remoting;

public abstract class File : MarshalByRefObject
{
	public abstract string Name { get; }

	public abstract string Path { get; }
}
