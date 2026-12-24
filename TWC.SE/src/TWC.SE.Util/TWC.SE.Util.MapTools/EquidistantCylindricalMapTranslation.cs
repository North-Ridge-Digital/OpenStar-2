using System;

namespace TWC.SE.Util.MapTools;

public class EquidistantCylindricalMapTranslation : MapTranslation
{
	public EquidistantCylindricalMapTranslation(MapPoint wp0, MapPoint wp1, PixelPoint mp0, PixelPoint mp1)
		: base(wp0, wp1, mp0, mp1)
	{
		double num = Math.Abs(wp1.Longitude - wp0.Longitude);
		double num2 = Math.Abs(wp1.Latitude - wp0.Latitude);
		m_params[0] = (m_params[1] = 0.0);
		if (num > 0.001)
		{
			double num3 = Math.Abs(mp1.X - mp0.X);
			m_params[0] = num3 / num;
		}
		if (num2 > 0.001)
		{
			double num4 = Math.Abs(mp1.Y - mp0.Y);
			m_params[1] = num4 / num2;
		}
		if (m_params[0] == 0.0)
		{
			m_params[0] = m_params[1];
		}
		if (m_params[1] == 0.0)
		{
			m_params[1] = m_params[0];
		}
		m_params[2] = (m_params[3] = 0.0);
		PixelPoint pixelPoint = MapToPixel(wp0) - mp0;
		m_params[2] = pixelPoint.X;
		m_params[3] = pixelPoint.Y;
		m_params[11] = 0.0;
	}

	public override MapPoint PixelToMap(PixelPoint pixelPoint)
	{
		double num = pixelPoint.X + m_params[2];
		double num2 = pixelPoint.Y + m_params[3];
		num /= m_params[0];
		num2 /= m_params[1];
		double lon = num / Math.Cos(Math.PI / 180.0 * m_params[11]);
		double lat = num2;
		return new MapPoint(lon, lat);
	}

	public override PixelPoint MapToPixel(MapPoint mapPoint)
	{
		double num = mapPoint.Longitude * Math.Cos(Math.PI / 180.0 * m_params[11]);
		double latitude = mapPoint.Latitude;
		num *= m_params[0];
		latitude *= m_params[1];
		num -= m_params[2];
		latitude -= m_params[3];
		return new PixelPoint(num, latitude);
	}
}
