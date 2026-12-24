using System;

namespace TWC.SE.Util.MapTools;

public abstract class MapTranslation : MapTool
{
	protected const double PI = Math.PI;

	protected const double RADIANS_PER_DEGREE = Math.PI / 180.0;

	protected double[] m_params = new double[12];

	public abstract MapPoint PixelToMap(PixelPoint mp);

	public abstract PixelPoint MapToPixel(MapPoint wp);

	public MapTranslation(MapPoint wp0, MapPoint wp1, PixelPoint mp0, PixelPoint mp1)
	{
	}
}
