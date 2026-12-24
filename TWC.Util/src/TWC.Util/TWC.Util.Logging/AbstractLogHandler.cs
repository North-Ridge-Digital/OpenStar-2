using System.Xml;

namespace TWC.Util.Logging;

public abstract class AbstractLogHandler : Log.IHandler
{
	private Log.EntryType logLevel;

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

	public bool UseForLogFailures { get; set; }

	public AbstractLogHandler()
	{
		LogLevel = Log.EntryType.Debug;
		UseForLogFailures = false;
	}

	public abstract void Write(XmlDocument doc);

	public bool WillLogEntry(Log.EntryType level)
	{
		return level >= LogLevel;
	}
}
