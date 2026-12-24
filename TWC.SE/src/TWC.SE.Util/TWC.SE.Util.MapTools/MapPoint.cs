namespace TWC.SE.Util.MapTools;

public class MapPoint
{
	private double longitude;

	private double latitude;

	public double Longitude
	{
		get
		{
			return longitude;
		}
		set
		{
			longitude = value;
		}
	}

	public double Latitude
	{
		get
		{
			return latitude;
		}
		set
		{
			latitude = value;
		}
	}

	public MapPoint()
	{
	}

	public MapPoint(double lon, double lat)
	{
		Longitude = lon;
		Latitude = lat;
	}
}
