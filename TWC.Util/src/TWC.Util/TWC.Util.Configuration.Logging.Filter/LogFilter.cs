using System.ComponentModel;
using System.Xml.Serialization;
using TWC.Util.Logging.Filter;

namespace TWC.Util.Configuration.Logging.Filter;

[XmlInclude(typeof(CompositeLogFilter))]
[XmlInclude(typeof(RegexLogFilter))]
[XmlInclude(typeof(StringMatchLogFilter))]
public abstract class LogFilter
{
	[Description("Invert the result of the filter")]
	[XmlAttribute]
	public bool Not;

	public abstract ILogFilter Make();
}
