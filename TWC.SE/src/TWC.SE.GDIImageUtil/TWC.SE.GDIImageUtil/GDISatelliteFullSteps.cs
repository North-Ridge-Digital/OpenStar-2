using System.Collections.Generic;
using System.Drawing;
using System.IO;
using TWC.SE.Util.Image;

namespace TWC.SE.GDIImageUtil;

public class GDISatelliteFullSteps : GDIFullProcessor
{
	public void Process(string imageFileName, string outputFileName, float lowerLeftX, float lowerLeftY, float cutWidth, float cutHeight, int finalWidth, int finalHeight, List<TWC.SE.Util.Image.Util.RGB_Color> colorList, uint maxAlpha, bool rgbMaskFlag, double xScale, double yScale, double longitude, double latitude, double upperLeftTieWidth, double upperLeftTieHeight, string tempFolderName)
	{
		Bitmap bitmap = PreProcess(imageFileName, lowerLeftX, lowerLeftY, cutWidth, cutHeight, finalWidth, finalHeight, colorList, tempFolderName);
		string sourceFileName = GeoReferenceFileMerc(xScale, yScale, longitude, latitude, upperLeftTieWidth, upperLeftTieHeight, tempFolderName, bitmap);
		File.Delete(outputFileName);
		File.Move(sourceFileName, outputFileName);
		bitmap.Dispose();
	}
}
