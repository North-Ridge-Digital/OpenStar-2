using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO;
using System.Runtime.InteropServices;
using FreeImageAPI;
using FreeImageAPI.Metadata;
using TWC.SE.Util.Image;
using TWC.Util;
using TWC.Util.Logging;

namespace TWC.SE.GDIImageUtil;

public class GDIFullProcessor
{
	public struct PrecipitationDetail
	{
		public uint Score;

		public uint Density;

		public string Name;

		public override string ToString()
		{
			return Name + ": Score = " + Score + ", Density = " + Density;
		}
	}

	private const int GtModelTypeGeoKey = 1024;

	private const int GtRasterTypeGeoKey = 1025;

	private const int GtCitationGeoKey = 1026;

	private const int GeographicTypeGeoKey = 2048;

	private const int GeogCitationGeoKey = 2049;

	private const int GeogGeodeticDatumGeoKey = 2050;

	private const int GeogLinearUnitsGeoKey = 2052;

	private const int GeogAngularUnitsGeoKey = 2054;

	private const int GeogEllipsoidGeoKey = 2056;

	private const int GeogSemiMajorAxisGeoKey = 2057;

	private const int GeogSemiMinorAxisGeoKey = 2058;

	private const int ProjCoordTransGeoKey = 3075;

	private const int ProjFalseEastingGeoKey = 3082;

	private const int ProjFalseNorthingGeoKey = 3083;

	private const int ProjCenterLongGeoKey = 3088;

	private const int ProjCenterLatGeoKey = 3089;

	private const int Short = 0;

	private const int Double = 34736;

	private const int Ascii = 34737;

	public PrecipitationDetail[] PrecipitationDetails;

	protected List<int> Locations;

	protected uint[] BorderColors = new uint[6] { 4290659990u, 4293624535u, 4294918399u, 4294914816u, 4278203391u, 4294902015u };

	protected Bitmap PreProcess(string imageFileName, float lowerLeftX, float lowerLeftY, float cutWidth, float cutHeight, int finalWidth, int finalHeight, List<TWC.SE.Util.Image.Util.RGB_Color> colorList, string tempFolderName)
	{
		if (!Directory.Exists(tempFolderName))
		{
			Directory.CreateDirectory(tempFolderName);
		}
		Bitmap bitmap;
		using (Bitmap inputFile = (Bitmap)Image.FromFile(imageFileName))
		{
			bitmap = CropScaleImage(inputFile, lowerLeftX, lowerLeftY, cutWidth, cutHeight, finalWidth, finalHeight);
		}
		MakeTransparent(colorList, bitmap);
		return bitmap;
	}

	protected string PreProcessString(string inputFileName, float lowerLeftX, float lowerLeftY, float cutWidth, float cutHeight, int finalWidth, int finalHeight, List<TWC.SE.Util.Image.Util.RGB_Color> colorList, string tempFolderName)
	{
		if (!Directory.Exists(tempFolderName))
		{
			Directory.CreateDirectory(tempFolderName);
		}
		using Bitmap inputFile = (Bitmap)Image.FromFile(inputFileName);
		using Bitmap bitmap = CropScaleImage(inputFile, lowerLeftX, lowerLeftY, cutWidth, cutHeight, finalWidth, finalHeight);
		MakeTransparent(colorList, bitmap);
		string tempFileName = Toolbox.GetTempFileName(tempFolderName, "SCALE_", ".tif");
		bitmap.Save(tempFileName, ImageFormat.Tiff);
		return tempFileName;
	}

	public int[] PrepareBorders(Bitmap scaleImage, int pixels, out BitmapData bitmapData, bool keepBorders)
	{
		int[] scanlines = GetScanlines(scaleImage, pixels, out bitmapData);
		if (keepBorders)
		{
			Locations = new List<int>(scanlines.Length / 10);
			for (int i = 0; i < scanlines.Length; i++)
			{
				uint num = (uint)scanlines[i];
				uint[] borderColors = BorderColors;
				foreach (uint num2 in borderColors)
				{
					if (num == num2)
					{
						Locations.Add(i);
						scanlines[i] = 0;
					}
				}
			}
		}
		return scanlines;
	}

	private int[] GetScanlines(Bitmap scaleImage, int pixels, out BitmapData bitmapData)
	{
		Rectangle rect = new Rectangle(0, 0, scaleImage.Width, scaleImage.Height);
		bitmapData = scaleImage.LockBits(rect, ImageLockMode.ReadWrite, scaleImage.PixelFormat);
		IntPtr scan = bitmapData.Scan0;
		int[] array = new int[pixels];
		Marshal.Copy(scan, array, 0, pixels);
		return array;
	}

	protected void PutBackBorders(bool keepBorders, int[] scanlines, List<int> locations)
	{
		if (!keepBorders)
		{
			return;
		}
		foreach (int location in locations)
		{
			scanlines[location] = -4307306;
		}
	}

	private Bitmap CropScaleImage(Image inputFile, float lowerLeftX, float lowerLeftY, float cutWidth, float cutHeight, int finalWidth, int finalHeight)
	{
		float num = (float)inputFile.Height - (lowerLeftY + cutHeight + 1f);
		Rectangle destRect = new Rectangle(0, 0, finalWidth, finalHeight);
		Bitmap bitmap = new Bitmap(finalWidth, finalHeight);
		using Graphics graphics = Graphics.FromImage(bitmap);
		Log.Debug("Crop/Scaling Image Width {0} Height {1} LowerLeftX {2} OriginY {3} CutWidth {4} CutHeight {5}", finalWidth, finalHeight, lowerLeftX, num, cutWidth, cutHeight);
		graphics.InterpolationMode = InterpolationMode.NearestNeighbor;
		graphics.DrawImage(inputFile, destRect, lowerLeftX, num, cutWidth, cutHeight, GraphicsUnit.Pixel);
		return bitmap;
	}

	private void MakeTransparent(IEnumerable<TWC.SE.Util.Image.Util.RGB_Color> colorList, Bitmap scaleImage)
	{
		foreach (TWC.SE.Util.Image.Util.RGB_Color color in colorList)
		{
			Color transparentColor = Color.FromArgb(color.R, color.G, color.B);
			scaleImage.MakeTransparent(transparentColor);
		}
	}

	private ImageCodecInfo GetEncoderInfo(string type)
	{
		ImageCodecInfo[] imageEncoders = ImageCodecInfo.GetImageEncoders();
		ImageCodecInfo[] array = imageEncoders;
		foreach (ImageCodecInfo imageCodecInfo in array)
		{
			if (imageCodecInfo.MimeType == type)
			{
				return imageCodecInfo;
			}
		}
		return null;
	}

	public string GeoReferenceFileMerc(double xScale, double yScale, double longitude, double latitude, double upperLeftTieWidth, double upperLeftTieHeight, string tempFolderName, Bitmap bmp)
	{
		FIBITMAP dib = FreeImage.CreateFromBitmap(bmp);
		try
		{
			ushort[] geoKeyDirectory = new ushort[68]
			{
				1, 1, 0, 16, 1024, 0, 1, 1, 1025, 0,
				1, 1, 1026, 34737, 18, 0, 2048, 0, 1, 32767,
				2049, 34737, 7, 18, 2050, 0, 1, 32767, 2052, 0,
				1, 9001, 2054, 0, 1, 9102, 2056, 0, 1, 7035,
				2057, 34736, 1, 0, 2058, 34736, 1, 1, 3075, 0,
				1, 7, 3082, 34736, 1, 2, 3083, 34736, 1, 3,
				3088, 34736, 1, 4, 3089, 34736, 1, 5
			};
			MDM_GEOTIFF mDM_GEOTIFF = new MDM_GEOTIFF(dib);
			mDM_GEOTIFF.GeoKeyDirectory = geoKeyDirectory;
			mDM_GEOTIFF.ModelPixelScale = new double[3]
			{
				xScale,
				Math.Abs(yScale),
				0.0
			};
			mDM_GEOTIFF.ModelTiePoints = new double[6] { 0.0, 0.0, 0.0, upperLeftTieWidth, upperLeftTieHeight, 0.0 };
			mDM_GEOTIFF.GeoASCIIParams = "IntelliStar II HD|Sphere|";
			mDM_GEOTIFF.GeoDoubleParams = new double[6] { 6378137.0, 6378137.0, 0.0, 0.0, longitude, latitude };
			string tempFileName = Toolbox.GetTempFileName(tempFolderName, "GEO_", ".tif");
			FreeImage.Save(FREE_IMAGE_FORMAT.FIF_TIFF, dib, tempFileName, FREE_IMAGE_SAVE_FLAGS.DEFAULT);
			return tempFileName;
		}
		finally
		{
			FreeImage.Unload(dib);
		}
	}
}
