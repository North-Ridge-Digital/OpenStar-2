using System.Xml;

namespace TWC.Util.Logging.Filter;

public interface ILogFilter
{
	bool Not { get; set; }

	bool Pass(XmlDocument doc);
}
