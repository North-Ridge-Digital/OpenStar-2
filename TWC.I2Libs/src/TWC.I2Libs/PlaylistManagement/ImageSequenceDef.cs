using System.IO;
using System.Text;
using System.Xml.Serialization;
using TWC.I2.Util;

namespace TWC.I2.PlaylistManagement
{
	[XmlType("ImageSequenceDef")]
	public class ImageSequenceDef : IGeoImageDef
	{
		private string type;

		private string area;

		private float lowerLeftLong;

		private float lowerLeftLat;

		private float upperRightLong;

		private float upperRightLat;

		private int imageWidth;

		private int imageHeight;

		private int maxImages;

		private int gap;

		private int interval;

		private int expiration;

		private int deletePadding;

		private string fileNameDateFormat;

		private double verticalAdjustment = 1.0;

		[XmlAttribute("type")]
		public string Type
		{
			get
			{
				return type;
			}
			set
			{
				type = value;
			}
		}

		[XmlAttribute("area")]
		public string Area
		{
			get
			{
				return area;
			}
			set
			{
				area = value;
			}
		}

		[XmlElement("LowerLeftLong")]
		public float LowerLeftLong
		{
			get
			{
				return lowerLeftLong;
			}
			set
			{
				lowerLeftLong = value;
			}
		}

		[XmlElement("LowerLeftLat")]
		public float LowerLeftLat
		{
			get
			{
				return lowerLeftLat;
			}
			set
			{
				lowerLeftLat = value;
			}
		}

		[XmlElement("UpperRightLong")]
		public float UpperRightLong
		{
			get
			{
				return upperRightLong;
			}
			set
			{
				upperRightLong = value;
			}
		}

		[XmlElement("UpperRightLat")]
		public float UpperRightLat
		{
			get
			{
				return upperRightLat;
			}
			set
			{
				upperRightLat = value;
			}
		}

		[XmlElement("OriginalImageHeight")]
		public int ImageHeight
		{
			get
			{
				return imageHeight;
			}
			set
			{
				imageHeight = value;
			}
		}

		[XmlElement("OriginalImageWidth")]
		public int ImageWidth
		{
			get
			{
				return imageWidth;
			}
			set
			{
				imageWidth = value;
			}
		}

		[XmlElement("MaxImages")]
		public int MaxImages
		{
			get
			{
				return maxImages;
			}
			set
			{
				maxImages = value;
			}
		}

		[XmlElement("Gap")]
		public int Gap
		{
			get
			{
				return gap;
			}
			set
			{
				gap = value;
			}
		}

		[XmlElement("ImagesInterval")]
		public int Interval
		{
			get
			{
				return interval;
			}
			set
			{
				interval = value;
			}
		}

		[XmlElement("Expiration")]
		public int Expiration
		{
			get
			{
				return expiration;
			}
			set
			{
				expiration = value;
			}
		}

		[XmlElement("DeletePadding")]
		public int DeletePadding
		{
			get
			{
				return deletePadding;
			}
			set
			{
				deletePadding = value;
			}
		}

		[XmlElement("FileNameDateFormat")]
		public string FileNameDateFormat
		{
			get
			{
				return fileNameDateFormat;
			}
			set
			{
				fileNameDateFormat = value;
			}
		}

		[XmlElement("VerticalAdjustment")]
		public double VerticalAdjustment
		{
			get
			{
				return verticalAdjustment;
			}
			set
			{
				verticalAdjustment = value;
			}
		}

		[XmlIgnore]
		public string ImageLocation => Path.GetFullPath(Path.Combine(Config.ImageRoot, Type + "." + Area));

		[XmlIgnore]
		public string GeoRefKey
		{
			get
			{
				StringBuilder key = new StringBuilder();
				key.Append(LowerLeftLong);
				key.Append('~');
				key.Append(LowerLeftLat);
				key.Append('~');
				key.Append(UpperRightLong);
				key.Append('~');
				key.Append(UpperRightLat);
				key.Append('~');
				key.Append(ImageHeight);
				key.Append('~');
				key.Append(ImageWidth);
				key.Append('~');
				key.Append(VerticalAdjustment);
				return key.ToString().Replace('-', '~');
			}
		}
	}
}
