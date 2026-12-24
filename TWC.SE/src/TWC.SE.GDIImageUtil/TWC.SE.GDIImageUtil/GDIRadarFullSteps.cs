using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.Runtime.InteropServices;
using TWC.SE.Util.Image;
using TWC.Util.Logging;
using imagesmooth2;

namespace TWC.SE.GDIImageUtil;

public class GDIRadarFullSteps : GDIFullProcessor
{
	public void Process(string imageFileName, string outputFileName, float lowerLeftX, float lowerLeftY, float cutWidth, float cutHeight, int finalWidth, int finalHeight, List<TWC.SE.Util.Image.Util.RGB_Color> colorList, uint maxAlpha, bool rgbMaskFlag, int radius, int scale, float round, int dropShadow, int gaussian, double xScale, double yScale, double longitude, double latitude, double upperLeftTieWidth, double upperLeftTieHeight, bool enableSmoothing, string tempFolderName, bool keepBorders)
	{
		Bitmap bitmap = PreProcess(imageFileName, lowerLeftX, lowerLeftY, cutWidth, cutHeight, finalWidth, finalHeight, colorList, tempFolderName);
		int pixels = bitmap.Width * bitmap.Height;
		BitmapData bitmapData;
		int[] scanlines = PrepareBorders(bitmap, pixels, out bitmapData, keepBorders);
		int[] scanlines2 = AddFluff(bitmap, scanlines, 30);
		scanlines2 = DoSmoothing(radius, scale, round, dropShadow, gaussian, bitmap, scanlines2, enableSmoothing, 30, out PrecipitationDetails);
		RemoveFluff(bitmap, scanlines, 30, scanlines2);
		PutBackBorders(keepBorders, scanlines, Locations);
		CopyBackToBitmap(pixels, bitmapData, scanlines);
		bitmap.UnlockBits(bitmapData);
		string sourceFileName = GeoReferenceFileMerc(xScale, yScale, longitude, latitude, upperLeftTieWidth, upperLeftTieHeight, tempFolderName, bitmap);
		File.Delete(outputFileName);
		File.Move(sourceFileName, outputFileName);
		bitmap.Dispose();
	}

	public int[] AddFluff(Bitmap scaleImage, int[] scanlines, int buffer)
	{
		int[] array = new int[(scaleImage.Width + buffer * 2) * (scaleImage.Height + buffer * 2)];
		int width = scaleImage.Width;
		int num = buffer * (width + buffer * 2);
		for (int i = 0; i < scaleImage.Height; i++)
		{
			num += buffer;
			int[] array2 = new int[width];
			Array.Copy(scanlines, i * scaleImage.Width, array2, 0, width);
			Array.Copy(array2, 0, array, num, width);
			num += width + buffer;
		}
		return array;
	}

	public void RemoveFluff(Bitmap scaleImage, int[] scanlines, int buffer, int[] fluffedScanlines)
	{
		int width = scaleImage.Width;
		int num = buffer * (width + buffer * 2);
		int[] array = new int[width];
		for (int i = 0; i < scaleImage.Height; i++)
		{
			num += buffer;
			Array.Copy(fluffedScanlines, num, array, 0, width);
			Array.Copy(array, 0, scanlines, width * i, width);
			num += width + buffer;
		}
	}

	private void CopyBackToBitmap(int pixels, BitmapData bitmapData, int[] scanlines)
	{
		Marshal.Copy(scanlines, 0, bitmapData.Scan0, pixels);
	}

	private unsafe int[] DoSmoothing(int radius, int scale, float round, int dropShadow, int gaussian, Image scaleImage, int[] scanlines, bool doSmoothing, int buffer, out PrecipitationDetail[] precipitationDetails)
	{
		using (SmoothImage smoothImage = new SmoothImage(scanlines, (short)(scaleImage.Width + buffer * 2), (short)(scaleImage.Height + buffer * 2), (short)radius, (short)scale, round, (short)dropShadow, (short)gaussian, useAltColors: true))
		{
			byte* ptr = smoothImage.ProcessImage();
			precipitationDetails = new PrecipitationDetail[5];
			for (int i = 0; i < precipitationDetails.Length; i++)
			{
				precipitationDetails[i].Score = smoothImage.GetPrecipitationScore((PrecipitationTypes)i);
				precipitationDetails[i].Density = smoothImage.GetPrecipitationDensity((PrecipitationTypes)i);
				precipitationDetails[i].Name = Enum.GetName(typeof(PrecipitationTypes), (PrecipitationTypes)i);
				Log.Debug("RadarImageDetails: " + precipitationDetails[i].ToString());
			}
			if (doSmoothing)
			{
				Marshal.Copy((IntPtr)ptr, scanlines, 0, (scaleImage.Width + buffer * 2) * (scaleImage.Height + buffer * 2));
			}
		}
		return scanlines;
	}
}
