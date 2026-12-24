using System.Collections.Generic;
using System.IO;
using System.Xml.Serialization;

namespace TWC.I2.PlaylistManagement
{
	[XmlType("entry")]
	public class ClipGroupEntry
	{
		private List<string> fileNames = new List<string>();

		[XmlAttribute("code")]
		public string Code { get; set; }

		[XmlAttribute("required")]
		public bool Required { get; set; }

		[XmlIgnore]
		public List<string> FileNames
		{
			get
			{
				return fileNames;
			}
			set
			{
				fileNames = value;
			}
		}

		[XmlIgnore]
		public int Order { get; set; }

		public bool Exists()
		{
			foreach (string fileName in FileNames)
			{
				if (!File.Exists(fileName))
				{
					return false;
				}
			}
			return fileNames.Count > 0;
		}
	}
}
