using System;

namespace Viz.Remoting;

public abstract class Font : Base, IDisposable
{
	public abstract string Location { get; }

	public abstract bool HasCharacter(char c);

	public abstract void Close();

	public void Dispose()
	{
		Close();
	}
}
