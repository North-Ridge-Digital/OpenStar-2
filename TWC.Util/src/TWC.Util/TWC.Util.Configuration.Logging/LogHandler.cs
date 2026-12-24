using System.ComponentModel;
using System.Xml.Serialization;
using TWC.Util.Configuration.Logging.Filter;
using TWC.Util.Logging;

namespace TWC.Util.Configuration.Logging;

[XmlInclude(typeof(SMTPLogHandler))]
[XmlInclude(typeof(ConsoleLogHandler))]
[XmlInclude(typeof(DebugLogHandler))]
[XmlInclude(typeof(UdpSendLogHandler))]
[XmlInclude(typeof(LogFileLogHandler))]
[XmlInclude(typeof(ErrorFloodHandler))]
[XmlInclude(typeof(FilteredLogHandler))]
public abstract class LogHandler
{
	protected Log.EntryType logLevel;

	protected LogFilter logFilter;

	protected bool useForLogFailures;

	[Description("This is the override log level for a handler. It is only effective if it is higher than the global log handler level. ")]
	public Log.EntryType LogLevel
	{
		get
		{
			return logLevel;
		}
		set
		{
			logLevel = value;
		}
	}

	[Description("This flag designates this log handler to be used for logging failures to other log handlers")]
	public bool UseForLogFailures
	{
		get
		{
			return useForLogFailures;
		}
		set
		{
			useForLogFailures = value;
		}
	}

	[XmlElement(Type = typeof(CompositeLogFilter))]
	[Description("Optional setting for applying a filter to this log handler.")]
	[XmlElement(Type = typeof(RegexLogFilter))]
	[XmlElement(Type = typeof(StringMatchLogFilter))]
	public LogFilter Filter
	{
		get
		{
			return logFilter;
		}
		set
		{
			logFilter = value;
		}
	}

	public abstract Log.IHandler Make();

	protected Log.IHandler Make(Log.IHandler h)
	{
		h.LogLevel = LogLevel;
		h.UseForLogFailures = UseForLogFailures;
		if (h is TWC.Util.Logging.FilteredLogHandler || Filter == null)
		{
			return h;
		}
		TWC.Util.Logging.FilteredLogHandler filteredLogHandler = new TWC.Util.Logging.FilteredLogHandler(Filter.Make(), h);
		filteredLogHandler.LogLevel = LogLevel;
		filteredLogHandler.UseForLogFailures = UseForLogFailures;
		return filteredLogHandler;
	}
}
