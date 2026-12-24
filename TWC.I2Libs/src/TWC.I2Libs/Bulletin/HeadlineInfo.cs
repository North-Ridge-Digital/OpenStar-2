using System.Xml.Serialization;
using System.Xml;

namespace TWC.I2.Bulletin
{
	[XmlType("HeadlineInfo")]
	public class HeadlineInfo
	{

		public static HeadlineInfo CreateFromNode(XmlNode node)
		{
			XmlSerializer xs = new XmlSerializer(typeof(HeadlineInfo));
			XmlNodeReader nr = new XmlNodeReader(node);
			return (HeadlineInfo)xs.Deserialize(nr);
		}
		public enum HeadlineType
		{
			Headline,
			MarineHeadline
		}

		private string phenomena = "";

		private string significance = "";

		private string action = "";

		private HeadlineType type;

		private string priority = "";

		[XmlIgnore]
		public string Key => Phenomena + Significance + Action + type;

		[XmlAttribute("phenomena")]
		public string Phenomena
		{
			get
			{
				return phenomena;
			}
			set
			{
				phenomena = value;
			}
		}

		[XmlAttribute("significance")]
		public string Significance
		{
			get
			{
				return significance;
			}
			set
			{
				significance = value;
			}
		}

		[XmlAttribute("action")]
		public string Action
		{
			get
			{
				return action;
			}
			set
			{
				action = value;
			}
		}

		[XmlAttribute("type")]
		public HeadlineType Type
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

		[XmlElement("Priority")]
		public string Priority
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
	}
}
