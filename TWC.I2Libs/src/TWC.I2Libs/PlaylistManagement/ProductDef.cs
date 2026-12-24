using System.Collections.Generic;
using System.Xml.Serialization;
using TWC.I2.Common;

namespace TWC.I2.PlaylistManagement
{
	[XmlType("Product")]
	public class ProductDef
	{
		private string name;

		private string scenePath;

		private List<DataRef> ruleDataRefs = new List<DataRef>();

		private IRuleset<PlaylistProperties> ruleset;

		private ProductConfig config;

		[XmlIgnore]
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

		[XmlElement("ScenePath")]
		public string ScenePath
		{
			get
			{
				return scenePath;
			}
			set
			{
				scenePath = value;
			}
		}

		[XmlArray("DataRefs")]
		public List<DataRef> RuleDataRefs
		{
			get
			{
				return ruleDataRefs;
			}
			set
			{
				ruleDataRefs = value;
			}
		}

		[XmlIgnore]
		public IRuleset<PlaylistProperties> Ruleset
		{
			get
			{
				return ruleset;
			}
			set
			{
				ruleset = value;
			}
		}

		[XmlIgnore]
		public ProductConfig Config
		{
			get
			{
				return config;
			}
			set
			{
				config = value;
			}
		}
	}
}
