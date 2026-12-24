using System.Collections.Generic;
using System.IO;
using System.Xml;
using System;
using TWC.I2.Util.DataAccess;
using TWC.SE.GDIImageUtil;
using TWC.SE.Util.Image;
using TWC.SE.Util.MapTools.Cuts;
using TWC.SE.Util.MapTools;
using TWC.SE.Util;
using TWC.Util.Logging;
using TWC.Util;

namespace TWC.I2.Util.ImageConfig
{
	public class OnDemandImageCutter
	{
		private double geoCoordinateLong;

		private double geoCoordinateLat;

		private double tieWidthDistance;

		private double tieHeightDistance;

		private float lowerLeftX;

		private float lowerLeftY;

		private float cutWidth;

		private float cutHeight;

		private int finalWidth;

		private int finalHeight;

		private ImageCutterParams.IMAGE_TYPE imageType;

		private List<TWC.SE.Util.Image.Util.RGB_Color> radarColorList;

		private List<TWC.SE.Util.Image.Util.RGB_Color> satelliteColorList;

		private uint maxAlphaLevel;

		private bool rgbMaskFlag;

		private string inputImageFileName;

		private string outputFileName;

		private double x_scale;

		private double y_scale;

		private Range r;

		public void Process(object settingsParameter)
		{
			ImageCutterParams settings = (ImageCutterParams)settingsParameter;
			Init(settings);
			Log.Info("Starting processing of image {0}", outputFileName);
			switch (imageType)
			{
			case ImageCutterParams.IMAGE_TYPE.RADAR:
			{
				GDIRadarFullSteps rfs = new GDIRadarFullSteps();
				rfs.Process(inputImageFileName, outputFileName, lowerLeftX, lowerLeftY, cutWidth, cutHeight, finalWidth, finalHeight, radarColorList, maxAlphaLevel, rgbMaskFlag, r.Radius, r.Scale, (float)r.Round, r.DropShadow, r.Gaussian, x_scale, y_scale, geoCoordinateLong, geoCoordinateLat, tieWidthDistance, tieHeightDistance, Config.EnableSmoothing, Path.Combine(Config.VolatileRoot, "ImageCut"), Config.SaveBorders);
				try
				{
					XmlDocument rec = new XmlDocument();
					XmlElement rootNode = XmlUtil.CreateElement(rec, "RadarImageDetails");
					string key = (settings.ImageSequenceDef.Type + "." + settings.ImageSequenceDef.Area + "." + Path.GetFileNameWithoutExtension(outputFileName)).ToLower();
					Log.Debug("Building RadarImageDetails - Key " + key);
					XmlUtil.CreateElement(rec, rootNode, "Key", key);
					int secondsUntilExpiration = settings.ImageSequenceDef.Interval * settings.ImageSequenceDef.MaxImages;
					XmlUtil.CreateElement(rec, rootNode, "ExpirationDate", DateTime.Now.AddSeconds(secondsUntilExpiration).ToString("yyyyMMddHHmmss"));
					XmlElement precipitationNode = XmlUtil.CreateElement(rec, rootNode, "Precipitation");
					GDIFullProcessor.PrecipitationDetail[] precipitationDetails = rfs.PrecipitationDetails;
					for (int i = 0; i < precipitationDetails.Length; i++)
					{
						GDIFullProcessor.PrecipitationDetail pd = precipitationDetails[i];
						XmlUtil.CreateAttribute(rec, precipitationNode, pd.Name + "Score", pd.Score);
						XmlUtil.CreateAttribute(rec, precipitationNode, pd.Name + "Density", pd.Density);
					}
					DataAccessLayer dal = new DataAccessLayer();
					dal.Store(rec);
				}
				catch (Exception ex)
				{
					Log.Error("Building RadarImageDetails - " + ex.Message);
				}
				break;
			}
			case ImageCutterParams.IMAGE_TYPE.RADSAT:
			case ImageCutterParams.IMAGE_TYPE.SATELLITE:
			{
				GDISatelliteFullSteps sfs = new GDISatelliteFullSteps();
				sfs.Process(inputImageFileName, outputFileName, lowerLeftX, lowerLeftY, cutWidth, cutHeight, finalWidth, finalHeight, satelliteColorList, maxAlphaLevel, rgbMaskFlag, x_scale, y_scale, geoCoordinateLong, geoCoordinateLat, tieWidthDistance, tieHeightDistance, Path.Combine(Config.VolatileRoot, "ImageCut"));
				break;
			}
			default:
				throw new Exception("Unknown image type");
			}
			Log.Info("Finished processing image {0}", outputFileName);
		}

		private void Init(ImageCutterParams icParams)
		{
			rgbMaskFlag = false;
			maxAlphaLevel = 255u;
			finalWidth = icParams.FinalWidthPixels;
			finalHeight = icParams.FinalHeightPixels;
			inputImageFileName = icParams.ImageFileName;
			outputFileName = icParams.OutputFileName;
			imageType = icParams.ImageType;
			if ((double)icParams.OnScreenWHRatio == 0.0)
			{
				icParams.OnScreenWHRatio = finalWidth / finalHeight;
			}
			string dir = Path.GetDirectoryName(icParams.OutputFileName);
			if (!Directory.Exists(dir))
			{
				Directory.CreateDirectory(dir);
			}
			radarColorList = new List<TWC.SE.Util.Image.Util.RGB_Color>();
			TWC.SE.Util.Image.Util.RGB_Color radZeros = default(TWC.SE.Util.Image.Util.RGB_Color);
			radZeros.R = (radZeros.G = (radZeros.B = 0));
			radarColorList.Add(radZeros);
			TWC.SE.Util.Image.Util.RGB_Color twenties = default(TWC.SE.Util.Image.Util.RGB_Color);
			twenties.R = (twenties.G = (twenties.B = 20));
			radarColorList.Add(twenties);
			satelliteColorList = new List<TWC.SE.Util.Image.Util.RGB_Color>();
			TWC.SE.Util.Image.Util.RGB_Color satZeros = default(TWC.SE.Util.Image.Util.RGB_Color);
			satZeros.R = (satZeros.G = (satZeros.B = 0));
			satelliteColorList.Add(satZeros);
			SmoothConfig smoothConfig = SETools.DeserializeObject<SmoothConfig>(Path.Combine(Config.ManagedConfigRoot, "SmoothConfig.xml"));
			r = smoothConfig.GetParamsForRange(icParams.HorizontalDistance);
			MapTranslation mapTranslation = new MercatorMapTranslation(new MapPoint(icParams.FullImageLowerLeftLong, icParams.FullImageLowerLeftLat), new MapPoint(icParams.FullImageUpperRightLong, icParams.FullImageUpperRightLat), new MapPoint(0.0, 0.0), new PixelPoint(0.0, 0.0), new PixelPoint(icParams.FullImageWidth, icParams.FullImageHeight));
			IMapCut mapInfo = MapTool.PerformCut("Mercator", new MapPoint(icParams.CenterPointLong, icParams.CenterPointLat), icParams.HorizontalDistance, icParams.OnScreenWHRatio);
			PixelPoint upperLeft = mapTranslation.MapToPixel(new MapPoint(mapInfo.LowerLeft.Longitude, mapInfo.UpperRight.Latitude));
			upperLeft.Y /= icParams.VerticalAdjustment;
			PixelPoint upperRight = mapTranslation.MapToPixel(new MapPoint(mapInfo.UpperRight.Longitude, mapInfo.UpperRight.Latitude));
			upperRight.Y /= icParams.VerticalAdjustment;
			PixelPoint lowerLeft = mapTranslation.MapToPixel(new MapPoint(mapInfo.LowerLeft.Longitude, mapInfo.LowerLeft.Latitude));
			lowerLeft.Y /= icParams.VerticalAdjustment;
			mapTranslation.MapToPixel(new MapPoint(mapInfo.UpperRight.Longitude, mapInfo.LowerLeft.Latitude)).Y /= icParams.VerticalAdjustment;
			MapPoint convUpperLeft = new MapPoint(mapInfo.LowerLeft.Longitude, mapInfo.UpperRight.Latitude);
			geoCoordinateLong = convUpperLeft.Longitude;
			geoCoordinateLat = convUpperLeft.Latitude;
			x_scale = MapTool.LongDegreesToMeters(convUpperLeft.Latitude, Math.Abs(mapInfo.UpperRight.Longitude - mapInfo.LowerLeft.Longitude)) / (double)icParams.FinalWidthPixels;
			double outputRatio = finalWidth / finalHeight;
			y_scale = outputRatio / (double)icParams.OnScreenWHRatio * x_scale;
			MapTranslation tieTranslation = new MercatorMapTranslation(convUpperLeft);
			PixelPoint tieDistance = tieTranslation.MapToPixel(convUpperLeft);
			tieWidthDistance = tieDistance.X;
			tieHeightDistance = tieDistance.Y;
			lowerLeftX = (float)lowerLeft.X;
			lowerLeftY = (float)lowerLeft.Y;
			cutWidth = (float)upperRight.X - (float)upperLeft.X;
			cutHeight = (float)upperLeft.Y - (float)lowerLeft.Y;
		}
	}
}
