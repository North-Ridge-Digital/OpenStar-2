using System.Xml.Serialization;

namespace TWC.I2.Util.ImageConfig
{
	public class Range
	{
		[XmlAttribute("min")]
		public int Min;

		[XmlAttribute("max")]
		public int Max;

		[XmlAttribute("type")]
		public string Type;

		public int Radius;

		public int Scale;

		public double Round;

		public int Gaussian;

		public int DropShadow;
	}
}
