using System.Xml.Serialization;

namespace TWC.I2.PlaylistManagement
{
	[XmlType("CMRDef")]
	public class CMRDef : IGeoImageDef
	{
		private string type;

		private string area;

		private float lowerLeftLong;

		private float lowerLeftLat;

		private float upperRightLong;

		private float upperRightLat;

		private string defaultFileName;

		private string fileName;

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

		[XmlElement("DefaultFileName")]
		public string DefaultFileName
		{
			get
			{
				return defaultFileName ?? fileName;
			}
			set
			{
				defaultFileName = value;
			}
		}

		[XmlElement("FileName")]
		public string FileName
		{
			get
			{
				return fileName;
			}
			set
			{
				fileName = value;
			}
		}
	}
}
