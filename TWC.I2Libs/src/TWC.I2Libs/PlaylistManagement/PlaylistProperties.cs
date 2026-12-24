using System.Collections.Generic;
using System.IO;
using System.Xml.Serialization;
using System.Xml;

namespace TWC.I2.PlaylistManagement
{
	[XmlType("PlaylistProps")]
	public class PlaylistProperties
	{

		public bool containsExclusiveProduct(string prodName)
		{
			return elist.Contains(prodName);
		}
		private bool active;

		private int priority;

		private string displayBucket = "";

		private string displayIcon = "";

		private int displayOrder;

		private int repeatStart;

		private int repeatInterval;

		private long duration;

		private long min;

		private long max;

		private long step;

		private string exclusiveProducts;

		private List<string> elist = new List<string>();

		private bool onlyShowInTransitionOnce;

		[XmlAttribute("active")]
		public bool Active
		{
			get
			{
				return active;
			}
			set
			{
				active = value;
			}
		}

		[XmlAttribute("priority")]
		public int Priority
		{
			get
			{
				return priority;
			}
			set
			{
				priority = value;
			}
		}

		[XmlAttribute("displayBucket")]
		public string DisplayBucket
		{
			get
			{
				return displayBucket;
			}
			set
			{
				displayBucket = value;
			}
		}

		[XmlAttribute("displayIcon")]
		public string DisplayIcon
		{
			get
			{
				return displayIcon;
			}
			set
			{
				displayIcon = value;
			}
		}

		[XmlAttribute("displayOrder")]
		public int DisplayOrder
		{
			get
			{
				return displayOrder;
			}
			set
			{
				displayOrder = value;
			}
		}

		[XmlAttribute("repeatStart")]
		public int RepeatStart
		{
			get
			{
				return repeatStart;
			}
			set
			{
				repeatStart = value;
			}
		}

		[XmlAttribute("repeatInterval")]
		public int RepeatInterval
		{
			get
			{
				return repeatInterval;
			}
			set
			{
				repeatInterval = value;
			}
		}

		[XmlAttribute("duration")]
		public long Duration
		{
			get
			{
				return duration;
			}
			set
			{
				duration = value;
			}
		}

		[XmlAttribute("min")]
		public long Min
		{
			get
			{
				return min;
			}
			set
			{
				min = value;
			}
		}

		[XmlAttribute("max")]
		public long Max
		{
			get
			{
				return max;
			}
			set
			{
				max = value;
			}
		}

		[XmlAttribute("step")]
		public long Step
		{
			get
			{
				return step;
			}
			set
			{
				step = value;
			}
		}

		[XmlAttribute("exclusiveProducts")]
		public string ExclusiveProducts
		{
			get
			{
				return exclusiveProducts;
			}
			set
			{
				exclusiveProducts = value;
				elist.Clear();
				string[] prods = exclusiveProducts.Split(',');
				string[] array = prods;
				foreach (string s in array)
				{
					elist.Add(s.Trim());
				}
			}
		}

		[XmlAttribute("onlyShowInTransitionOnce")]
		public bool OnlyShowInTransitionOnce
		{
			get
			{
				return onlyShowInTransitionOnce;
			}
			set
			{
				onlyShowInTransitionOnce = value;
			}
		}

		public static PlaylistProperties Parse(XmlNode resultNode)
		{
			XmlSerializer xs = new XmlSerializer(typeof(PlaylistProperties));
			string result = resultNode.OuterXml;
			return (PlaylistProperties)xs.Deserialize(new StringReader(result));
		}

		public override string ToString()
		{
			return "PlaylistProperties(active:" + active + ", priority:" + priority + ", displayBucket:" + (displayBucket ?? "null") + ", displayIcon:" + (displayIcon ?? "null") + ", displayOrder:" + displayOrder + ", duration:" + duration + ", min:" + min + ", max:" + max + ", step:" + max + ", repeatStart:" + repeatStart + ", repeatInterval:" + repeatInterval + ", onlyShowInTransitionOnce:" + onlyShowInTransitionOnce;
		}
	}
}
