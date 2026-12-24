namespace Viz.Remoting;

public abstract class Rotation : Base
{
	public abstract Vector3f Value { get; set; }

	public abstract Animation Animation { get; }
}
