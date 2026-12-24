namespace Viz.Remoting;

public abstract class Position : Base
{
	public abstract Vector3f Value { get; set; }

	public abstract Animation Animation { get; }
}
