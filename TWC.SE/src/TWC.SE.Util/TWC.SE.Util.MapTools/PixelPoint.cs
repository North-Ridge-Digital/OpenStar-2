namespace TWC.SE.Util.MapTools;

public class PixelPoint
{
	private double x;

	private double y;

	public double X
	{
		get
		{
			return x;
		}
		set
		{
			x = value;
		}
	}

	public double Y
	{
		get
		{
			return y;
		}
		set
		{
			y = value;
		}
	}

	public PixelPoint(double x, double y)
	{
		X = x;
		Y = y;
	}

	public static PixelPoint operator -(PixelPoint a, PixelPoint b)
	{
		return new PixelPoint(a.X - b.X, a.Y - b.Y);
	}
}
