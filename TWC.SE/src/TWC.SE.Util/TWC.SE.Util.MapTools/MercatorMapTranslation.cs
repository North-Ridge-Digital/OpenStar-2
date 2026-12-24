using System;

namespace TWC.SE.Util.MapTools;

public class MercatorMapTranslation : MapTranslation
{
	private double lam0;

	private double k0;

	public MercatorMapTranslation(MapPoint mapNaturalOrigin)
		: base(null, null, null, null)
	{
		k0 = Math.Cos(mapNaturalOrigin.Latitude * (Math.PI / 180.0));
		lam0 = mapNaturalOrigin.Longitude * (Math.PI / 180.0);
		m_params[0] = 6378137.0;
		m_params[1] = 6378137.0;
	}

	public MercatorMapTranslation(MapPoint mapLowerLeft, MapPoint mapUpperRight, MapPoint mapNaturalOrigin, PixelPoint pixelLowerLeft, PixelPoint pixelUpperRight)
		: base(mapLowerLeft, mapUpperRight, pixelLowerLeft, pixelUpperRight)
	{
		k0 = Math.Cos(mapNaturalOrigin.Latitude * (Math.PI / 180.0));
		lam0 = mapNaturalOrigin.Longitude * (Math.PI / 180.0);
		m_params[0] = (pixelUpperRight.X - pixelLowerLeft.X) / ((mapUpperRight.Longitude - mapLowerLeft.Longitude) * (Math.PI / 180.0));
		m_params[1] = m_params[0];
		m_params[2] = (m_params[3] = 0.0);
		PixelPoint pixelPoint = MapToPixel(mapLowerLeft) - pixelLowerLeft;
		m_params[2] = pixelPoint.X;
		m_params[3] = pixelPoint.Y;
	}

	public override MapPoint PixelToMap(PixelPoint pixelPoint)
	{
		double num = pixelPoint.X + m_params[2];
		double num2 = pixelPoint.Y + m_params[3];
		num /= m_params[0];
		num2 /= m_params[1];
		double num3 = num / k0;
		double num4 = ((num2 >= 0.0) ? 1.0 : (-1.0));
		double num5 = num4 * (Math.Atan(Math.Exp(num4 * num2 / k0)) - Math.PI / 4.0) * 2.0;
		return new MapPoint((num3 + lam0) / (Math.PI / 180.0), num5 / (Math.PI / 180.0));
	}

	public override PixelPoint MapToPixel(MapPoint mapPoint)
	{
		double num = Math.PI / 180.0 * mapPoint.Longitude;
		double num2 = Math.PI / 180.0 * mapPoint.Latitude;
		double num3 = k0 * (num - lam0);
		double num4 = ((num2 >= 0.0) ? 1.0 : (-1.0));
		double num5 = k0 * num4 * Math.Log(Math.Tan(Math.PI / 4.0 + num4 * num2 / 2.0));
		num3 *= m_params[0];
		num5 *= m_params[1];
		num3 -= m_params[2];
		num5 -= m_params[3];
		return new PixelPoint(num3, num5);
	}
}
