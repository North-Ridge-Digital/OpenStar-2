using TWC.I2.PlaylistManagement;

namespace TWC.I2.Util.ImageConfig
{
	public class ImageCutterParams
	{
		public enum IMAGE_TYPE
		{
			RADAR,
			RADSAT,
			SATELLITE
		}

		public string ImageFileName;

		public string OutputFileName;

		public double CenterPointLong;

		public double CenterPointLat;

		public double HorizontalDistance;

		public double FullImageLowerLeftLong;

		public double FullImageLowerLeftLat;

		public double FullImageUpperRightLong;

		public double FullImageUpperRightLat;

		public int FullImageWidth;

		public int FullImageHeight;

		public int FinalWidthPixels;

		public int FinalHeightPixels;

		public float OnScreenWHRatio;

		public IMAGE_TYPE ImageType;

		public double distanceToUpperLeftX;

		public double distanceToUpperLeftY;

		public double VerticalAdjustment;

		public ImageSequenceDef ImageSequenceDef;
	}
}
