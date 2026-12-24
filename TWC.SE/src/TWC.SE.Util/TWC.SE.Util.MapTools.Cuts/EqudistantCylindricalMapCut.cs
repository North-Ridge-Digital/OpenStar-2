namespace TWC.SE.Util.MapTools.Cuts;

public class EqudistantCylindricalMapCut : IMapCut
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

	public EqudistantCylindricalMapCut(MapPoint lowerLeft, MapPoint upperRight)
	{
		this.lowerLeft = lowerLeft;
		this.upperRight = upperRight;
		centerPoint = new MapPoint();
		CalcCenterPoint();
		CalcHorizontalDistance();
		CalcScaleXYRatio();
	}

	public EqudistantCylindricalMapCut(MapPoint centerPoint, double horizontalFullDistance, double scaleXYRatio)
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
		double num3 = num2 / (scaleXYRatio * 2.0);
		lowerLeft.Latitude = centerPoint.Latitude - num3;
		upperRight.Latitude = centerPoint.Latitude + num3;
	}

	public EqudistantCylindricalMapCut(MapPoint centerPoint, double horizontalFullDistance, int XScale, int YScale)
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
		scaleXYRatio = (upperRight.Longitude - lowerLeft.Longitude) / (upperRight.Latitude - lowerLeft.Latitude);
	}
}
