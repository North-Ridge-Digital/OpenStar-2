using System;
using TWC.SE.Util.MapTools.Cuts;

namespace TWC.SE.Util.MapTools;

public class MapTool
{
	public const double EARTH_RADIUS_METERS = 6378137.0;

	public const double RADIAN = Math.PI / 180.0;

	public static double NauticalMilesToLongDegrees(double lat, double nmiles)
	{
		double num = Math.Cos(lat * (Math.PI / 180.0));
		return nmiles / (60.075 * num);
	}

	public static double LongDegreesToNauticalMiles(double lat, double degrees)
	{
		double num = Math.Cos(lat * (Math.PI / 180.0));
		return degrees * 60.075 * num;
	}

	public static double LongDegreesToMeters(double lat, double degrees)
	{
		double num = Math.Cos(lat * (Math.PI / 180.0));
		return degrees * 111319.458 * num;
	}

	public static double GetDistance(MapPoint p1, MapPoint p2)
	{
		double num = p1.Longitude * (Math.PI / 180.0);
		double num2 = p2.Longitude * (Math.PI / 180.0);
		double num3 = p1.Latitude * (Math.PI / 180.0);
		double num4 = p2.Latitude * (Math.PI / 180.0);
		return Math.Acos(Math.Cos(num3) * Math.Cos(num) * Math.Cos(num4) * Math.Cos(num2) + Math.Cos(num3) * Math.Sin(num) * Math.Cos(num4) * Math.Sin(num2) + Math.Sin(num3) * Math.Sin(num4)) * 6378137.0;
	}

	public static IMapCut PerformCut(string projection, MapPoint centerPoint, double horizontalFullDistance, double aspectRatio)
	{
		switch (projection)
		{
		case "Mercator":
			return new MercatorMapCut(centerPoint, horizontalFullDistance, aspectRatio);
		case "EqudistantCylindrical":
			return new EqudistantCylindricalMapCut(centerPoint, horizontalFullDistance, aspectRatio);
		case "Mercator+EqudistantCylindrical":
		{
			IMapCut mapCut = new MercatorMapCut(centerPoint, horizontalFullDistance, aspectRatio);
			return new EqudistantCylindricalMapCut(mapCut.LowerLeft, mapCut.UpperRight);
		}
		default:
			return null;
		}
	}

	public static IMapCut PerformCut(string projection, MapPoint lowerLeft, MapPoint upperRight)
	{
		return projection switch
		{
			"Mercator" => new MercatorMapCut(lowerLeft, upperRight), 
			"EqudistantCylindrical" => new EqudistantCylindricalMapCut(lowerLeft, upperRight), 
			_ => null, 
		};
	}
}
