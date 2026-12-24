using System.Collections.Generic;
using System.ComponentModel;
using System.Linq;
using System.Xml.Serialization;
using TWC.Util.Logging.Filter;

namespace TWC.Util.Configuration.Logging.Filter;

[Description("Composable log Filter.")]
public class CompositeLogFilter : LogFilter
{
	[XmlArrayItem(typeof(RegexLogFilter))]
	[XmlArrayItem(typeof(StringMatchLogFilter))]
	[XmlArrayItem(typeof(CompositeLogFilter))]
	[Description("Filters to be applied to log content.")]
	public List<LogFilter> Filters = new List<LogFilter>();

	[Description("Operation to be performed between filters.")]
	[XmlAttribute("Op")]
	public TWC.Util.Logging.Filter.CompositeLogFilter.OperationType Operation = TWC.Util.Logging.Filter.CompositeLogFilter.OperationType.Or;

	public override ILogFilter Make()
	{
		List<ILogFilter> filters = Filters.Select((LogFilter f) => f.Make()).ToList();
		TWC.Util.Logging.Filter.CompositeLogFilter compositeLogFilter = new TWC.Util.Logging.Filter.CompositeLogFilter();
		compositeLogFilter.Filters = filters;
		compositeLogFilter.Operation = Operation;
		compositeLogFilter.Not = Not;
		return compositeLogFilter;
	}
}
