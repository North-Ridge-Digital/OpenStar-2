using System;

namespace TWC.SE.Util.MapTools.Cuts;

public class MercatorMapCut : IMapCut
{
	private MapPoint centerPoint;

	private double horizontalDistance;

	private double scaleXYRatio;

	private MapPoint lowerLeft;

	private MapPoint upperRight;

	public MapPoint LowerLeft => lowerLeft;

	public MapPoint UpperRight => upperRight;

	public MapPoint CenterPoint => centerPoint;

	public double HorizontalDistance => horizontalDistance;

	public double AspectRatio => scaleXYRatio;

	public MercatorMapCut(MapPoint lowerLeft, MapPoint upperRight)
	{
		this.lowerLeft = lowerLeft;
		this.upperRight = upperRight;
		centerPoint = new MapPoint();
		CalcCenterPoint();
		CalcHorizontalDistance();
		CalcScaleXYRatio();
	}

	public MercatorMapCut(MapPoint centerPoint, double horizontalFullDistance, double scaleXYRatio)
	{
		horizontalDistance = horizontalFullDistance;
		this.scaleXYRatio = scaleXYRatio;
		this.centerPoint = centerPoint;
		upperRight = new MapPoint();
		lowerLeft = new MapPoint();
		double num = MapTool.NauticalMilesToLongDegrees(centerPoint.Latitude, horizontalFullDistance / 2.0);
		lowerLeft.Longitude = centerPoint.Longitude - num;
		upperRight.Longitude = centerPoint.Longitude + num;
		double num2 = upperRight.Longitude - lowerLeft.Longitude;
		double num3 = 1.0 / scaleXYRatio;
		double map_scale;
		double num4;
		if (num3 < 1.0)
		{
			map_scale = 360.0 / num3 / num2;
			num4 = 180.0;
		}
		else
		{
			map_scale = 360.0 / num2;
			num4 = 180.0 * num3;
		}
		double num5 = MapToImage(centerPoint.Latitude, map_scale);
		lowerLeft.Latitude = ImageToMap(num5 - num4, map_scale);
		upperRight.Latitude = ImageToMap(num5 + num4, map_scale);
	}

	public MercatorMapCut(MapPoint centerPoint, double horizontalFullDistance, int XScale, int YScale)
		: this(centerPoint, horizontalFullDistance, (double)XScale / (double)YScale)
	{
	}

	public bool IsPointOnMap(MapPoint point)
	{
		if (point.Longitude >= lowerLeft.Longitude && point.Longitude <= upperRight.Longitude && point.Latitude >= lowerLeft.Latitude)
		{
			return point.Latitude <= upperRight.Latitude;
		}
		return false;
	}

	private void CalcCenterPoint()
	{
		centerPoint.Longitude = lowerLeft.Longitude + (upperRight.Longitude - lowerLeft.Longitude) / 2.0;
		centerPoint.Latitude = lowerLeft.Latitude + (upperRight.Latitude - lowerLeft.Latitude) / 2.0;
	}

	private void CalcHorizontalDistance()
	{
		horizontalDistance = MapTool.LongDegreesToNauticalMiles(CenterPoint.Latitude, upperRight.Longitude - lowerLeft.Longitude);
	}

	private void CalcScaleXYRatio()
	{
		throw new NotImplementedException();
	}

	private double MapToImage(double lat, double map_scale)
	{
		double num = lat * (Math.PI / 180.0);
		num = Math.Log(Math.Tan(Math.PI / 4.0 + num / 2.0));
		num /= Math.PI / 180.0;
		return num * map_scale;
	}

	private double ImageToMap(double y, double map_scale)
	{
		double num = y / map_scale;
		num *= Math.PI / 180.0;
		num = Math.Exp(num);
		num = Math.Atan(num);
		num = (num - Math.PI / 4.0) * 2.0;
		return num / (Math.PI / 180.0);
	}
}
