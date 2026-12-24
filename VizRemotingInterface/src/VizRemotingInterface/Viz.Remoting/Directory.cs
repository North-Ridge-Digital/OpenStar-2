using System;
using System.Collections.Generic;

namespace Viz.Remoting;

public abstract class Directory : MarshalByRefObject
{
	public abstract string Name { get; }

	public abstract string Path { get; }

	public abstract IEnumerable<Directory> Directories { get; }

	public abstract IEnumerable<File> Files { get; }
}
