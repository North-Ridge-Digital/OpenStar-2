using System.ComponentModel;
using System.Xml.Serialization;
using TWC.Util.Logging;

namespace TWC.Util.Configuration.Logging;

[Description("Sends log entry on to the provided log handler only if it passes the provided filter.")]
public class FilteredLogHandler : LogHandler
{
	[Description("Log handler to pass filtered log content to.")]
	[XmlElement(Type = typeof(SMTPLogHandler))]
	[XmlElement(Type = typeof(FilteredLogHandler))]
	[XmlElement(Type = typeof(ErrorFloodHandler))]
	[XmlElement(Type = typeof(LogFileLogHandler))]
	[XmlElement(Type = typeof(DebugLogHandler))]
	[XmlElement(Type = typeof(ConsoleLogHandler))]
	[XmlElement(Type = typeof(UdpSendLogHandler))]
	public LogHandler LogHandler;

	public override Log.IHandler Make()
	{
		return Make(new TWC.Util.Logging.FilteredLogHandler(base.Filter.Make(), LogHandler.Make()));
	}
}
