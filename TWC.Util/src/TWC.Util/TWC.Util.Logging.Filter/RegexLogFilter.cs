using System;
using System.Text.RegularExpressions;
using System.Xml;

namespace TWC.Util.Logging.Filter;

public class RegexLogFilter : ILogFilter
{
	public bool Not { get; set; }

	public Regex RE { get; set; }

	public RegexLogFilter(Regex re, bool not = false)
	{
		if (re == null)
		{
			throw new ArgumentNullException("re");
		}
		RE = re;
		Not = not;
	}

	public bool Pass(XmlDocument doc)
	{
		return Not ^ RE.IsMatch(doc.OuterXml);
	}
}
