using System;

namespace Viz.Remoting;

public abstract class Image : Base, IDisposable
{
	public abstract Vector2i Size { get; }

	public abstract string Location { get; }

	public abstract void Close();

	public void Dispose()
	{
		Close();
	}
}
