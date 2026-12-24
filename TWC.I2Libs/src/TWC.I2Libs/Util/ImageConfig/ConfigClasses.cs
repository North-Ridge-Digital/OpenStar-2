using System.Collections.Generic;
using System.Xml.Serialization;

namespace TWC.I2.Util.ImageConfig
{
	public class SmoothConfig
	{
		[XmlArrayItem("Range", typeof(Range))]
		public List<Range> ValidRanges;

		[XmlElement("DefaultRange")]
		public Range DefaultRange;

		public Range GetParamsForRange(double distance)
		{
			foreach (Range r in ValidRanges)
			{
				bool hasMax = false;
				bool hasMin = false;
				if (r.Max != 0)
				{
					hasMax = true;
				}
				if (r.Min != 0)
				{
					hasMin = true;
				}
				if (!hasMin && distance <= (double)r.Max)
				{
					return r;
				}
				if (hasMax && hasMin && distance >= (double)r.Min && distance <= (double)r.Max)
				{
					return r;
				}
				if (!hasMax && distance >= (double)r.Max)
				{
					return r;
				}
			}
			return DefaultRange;
		}
	}
}
