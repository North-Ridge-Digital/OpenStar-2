using System;
using System.ComponentModel;
using System.Xml.Serialization;
using TWC.Util.Logging.Filter;

namespace TWC.Util.Configuration.Logging.Filter;

[Description("Filters via a string match.")]
public class StringMatchLogFilter : LogFilter
{
	[Description("String that must be contained in log content to pass filter.")]
	public string MatchString;

	[XmlAttribute("StringComparison")]
	[Description("Type of string comparison (InvariantCultureIgnoreCase:DEFAULT)")]
	public StringComparison ComparisonType = StringComparison.InvariantCultureIgnoreCase;

	[Description("Method of string comparison (StartsWith:DEFAULT, Contains, EndsWith)")]
	[XmlAttribute("Method")]
	public TWC.Util.Logging.Filter.StringMatchLogFilter.ComparisonMethod ComparisonMethod;

	public override ILogFilter Make()
	{
		TWC.Util.Logging.Filter.StringMatchLogFilter stringMatchLogFilter = new TWC.Util.Logging.Filter.StringMatchLogFilter();
		stringMatchLogFilter.ComparisonType = ComparisonType;
		stringMatchLogFilter.MatchString = MatchString;
		stringMatchLogFilter.Method = ComparisonMethod;
		stringMatchLogFilter.Not = Not;
		return stringMatchLogFilter;
	}
}
