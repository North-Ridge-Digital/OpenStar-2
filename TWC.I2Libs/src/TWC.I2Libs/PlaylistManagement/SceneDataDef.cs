using System.Collections.Generic;
using System.Xml.Serialization;

namespace TWC.I2.PlaylistManagement
{
	[XmlType("SceneRefs")]
	public class SceneDataDef
	{
		private string version;

		private List<DataRef> dataRefs = new List<DataRef>();

		[XmlAttribute("version")]
		public string Version
		{
			get
			{
				return version;
			}
			set
			{
				version = value;
			}
		}

		[XmlArray("Refs")]
		public List<DataRef> SceneDataRefs
		{
			get
			{
				return dataRefs;
			}
			set
			{
				dataRefs = value;
			}
		}
	}
}
