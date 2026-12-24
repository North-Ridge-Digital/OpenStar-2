using System.Xml.Serialization;

namespace TWC.I2.PlaylistManagement
{
	[XmlType("vocalClip")]
	public class VocalClip
	{
		private int maxDuration;

		private string fileType;

		private double builtDuration;

		private string outFileName;

		private int index;

		private ClipGroup group;

		[XmlAttribute("maxDuration")]
		public int MaxDuration
		{
			get
			{
				return maxDuration;
			}
			set
			{
				maxDuration = value;
			}
		}

		[XmlAttribute("type")]
		public string FileType
		{
			get
			{
				return fileType;
			}
			set
			{
				fileType = value;
			}
		}

		[XmlIgnore]
		public double BuiltDuration
		{
			get
			{
				return builtDuration;
			}
			set
			{
				builtDuration = value;
			}
		}

		[XmlIgnore]
		public string OutFileName
		{
			get
			{
				return outFileName;
			}
			set
			{
				outFileName = value;
			}
		}

		[XmlIgnore]
		public int Index
		{
			get
			{
				return index;
			}
			set
			{
				index = value;
			}
		}

		[XmlIgnore]
		public ClipGroup Group
		{
			get
			{
				return group;
			}
			set
			{
				group = value;
			}
		}
	}
}
