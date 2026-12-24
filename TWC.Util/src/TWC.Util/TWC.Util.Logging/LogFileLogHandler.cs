using System.Xml;

namespace TWC.Util.Logging;

public class LogFileLogHandler : AbstractLogHandler
{
	private LogFile log;

	public LogFileLogHandler(string baseName)
		: this(baseName, "log", 24)
	{
	}

	public LogFileLogHandler(string baseName, string extension, int rotationsPerDay, int rotationMaxRetries = 10)
	{
		bool timestampEntry = false;
		log = new LogFile(baseName, extension, rotationsPerDay, timestampEntry, "", rotationMaxRetries);
	}

	public override void Write(XmlDocument doc)
	{
		log.Write(doc);
	}
}
