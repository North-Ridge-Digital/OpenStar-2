using System;

namespace TWC.I2.Util
{
	internal class GeoUtility
	{
		public static double distance(double lat1, double lon1, double lat2, double lon2, char unit)
		{
			double rTheta = (lon1 - lon2) * Math.PI / 180.0;
			double rLat1 = lat1 * Math.PI / 180.0;
			double rLat2 = lat2 * Math.PI / 180.0;
			double dist = Math.Sin(rLat1) * Math.Sin(rLat2) + Math.Cos(rLat1) * Math.Cos(rLat2) * Math.Cos(rTheta);
			dist = Math.Acos(dist);
			dist = dist / Math.PI * 180.0;
			dist = dist * 60.0 * 1.1515;
			switch (unit)
			{
			case 'K':
				dist *= 1.609344;
				break;
			case 'N':
				dist *= 0.8684;
				break;
			}
			return dist;
		}
	}
}
