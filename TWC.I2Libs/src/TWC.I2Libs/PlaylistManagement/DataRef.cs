using System.Xml.Serialization;
using System.Xml;

namespace TWC.I2.PlaylistManagement
{
	[XmlType("Ref")]
	public class DataRef
	{
		private string name;

		private string key;

		private string dataType;

		private bool noLookupRequired;

		private string template;

		private string subType;

		private string mapSize;

		private int mapWidth;

		private int mapHeight;

		private float mapWHRatio;

		private ImageSequenceDef imageSeq;

		private string resolvedKey;

		private XmlDocument data;

		private bool allFieldsRequired;

		[XmlAttribute("name")]
		public string Name
		{
			get
			{
				return name;
			}
			set
			{
				name = value;
			}
		}

		[XmlAttribute("key")]
		public string Key
		{
			get
			{
				return key;
			}
			set
			{
				key = value;
			}
		}

		[XmlAttribute("dataType")]
		public string DataType
		{
			get
			{
				return dataType;
			}
			set
			{
				dataType = value;
			}
		}

		[XmlAttribute("noLookupRequired")]
		public bool NoLookupRequired
		{
			get
			{
				return noLookupRequired;
			}
			set
			{
				noLookupRequired = value;
			}
		}

		[XmlAttribute("template")]
		public string Template
		{
			get
			{
				return template;
			}
			set
			{
				template = value;
			}
		}

		[XmlAttribute("subType")]
		public string SubType
		{
			get
			{
				return subType;
			}
			set
			{
				subType = value;
			}
		}

		[XmlAttribute("mapSize")]
		public string MapSize
		{
			get
			{
				return mapSize;
			}
			set
			{
				mapSize = value;
				string[] vals = mapSize.Split(',');
				int w = int.Parse(vals[0]);
				int h = int.Parse(vals[1]);
				mapWHRatio = (float)w / (float)h;
				mapWidth = OptimalMapDimension(w);
				mapHeight = OptimalMapDimension(h);
			}
		}

		[XmlIgnore]
		public float MapWHRatio => mapWHRatio;

		[XmlIgnore]
		public int MapWidth => mapWidth;

		[XmlIgnore]
		public int MapHeight => mapHeight;

		[XmlIgnore]
		public ImageSequenceDef ImageSeq
		{
			get
			{
				return imageSeq;
			}
			set
			{
				imageSeq = value;
			}
		}

		[XmlIgnore]
		public string ResolvedKey
		{
			get
			{
				return resolvedKey;
			}
			set
			{
				resolvedKey = value;
			}
		}

		[XmlIgnore]
		public XmlDocument Data
		{
			get
			{
				return data;
			}
			set
			{
				data = value;
			}
		}

		[XmlIgnore]
		public bool AllFieldsRequired
		{
			get
			{
				return allFieldsRequired;
			}
			set
			{
				allFieldsRequired = value;
			}
		}

		public static DataRef CreateFromNode(XmlNode node)
		{
			XmlSerializer xs = new XmlSerializer(typeof(DataRef));
			XmlNodeReader nr = new XmlNodeReader(node);
			return (DataRef)xs.Deserialize(nr);
		}

		private int OptimalMapDimension(int sz)
		{
			if (sz > 768)
			{
				return 1024;
			}
			if (sz > 384)
			{
				return 512;
			}
			return 256;
		}
	}
}
