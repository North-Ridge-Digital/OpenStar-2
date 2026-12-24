using System.ComponentModel;
using System.Text.RegularExpressions;
using System.Xml.Serialization;
using TWC.Util.Logging.Filter;

namespace TWC.Util.Configuration.Logging.Filter;

[Description("Regular Expression Log Filter.")]
public class RegexLogFilter : LogFilter
{
	[XmlElement("RegEx")]
	[Description("Regular Expression.")]
	public string RegexPattern;

	[Description("Regular Expression Options (SingleLine|IgnoreCase:DEFAULT")]
	public RegexOptions RegexOptions = RegexOptions.IgnoreCase | RegexOptions.Singleline;

	public override ILogFilter Make()
	{
		return new TWC.Util.Logging.Filter.RegexLogFilter(new Regex(RegexPattern, RegexOptions), Not = Not);
	}
}
