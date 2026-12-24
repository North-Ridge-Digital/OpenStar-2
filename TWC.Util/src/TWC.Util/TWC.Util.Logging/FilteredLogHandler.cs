using System;
using System.Xml;
using TWC.Util.Logging.Filter;

namespace TWC.Util.Logging;

public class FilteredLogHandler : AbstractLogHandler
{
	private ILogFilter filter;

	private Log.IHandler logHandler;

	public FilteredLogHandler(ILogFilter filter, Log.IHandler logHandler)
	{
		if (filter == null)
		{
			throw new ArgumentNullException("filter");
		}
		if (logHandler == null)
		{
			throw new ArgumentNullException("logHandler");
		}
		this.filter = filter;
		this.logHandler = logHandler;
	}

	public override void Write(XmlDocument doc)
	{
		if (filter.Pass(doc))
		{
			logHandler.Write(doc);
		}
	}
}
