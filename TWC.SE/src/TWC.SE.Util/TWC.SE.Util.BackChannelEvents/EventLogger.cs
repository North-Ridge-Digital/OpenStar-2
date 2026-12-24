using System;
using System.IO;
using System.Reflection;
using System.Xml;
using TWC.Util;
using TWC.Util.Logging;

namespace TWC.SE.Util.BackChannelEvents;

public static class EventLogger
{
	public static string LogDir;

	private static LogFile log;

	public static void LogEvent(IAppEvent evt)
	{
		log = GetLogger();
		try
		{
			XmlDocument xmlDocument = evt.GenerateEventInfo();
			if (xmlDocument != null)
			{
				log.Write(xmlDocument);
			}
		}
		catch (Exception ex)
		{
			Log.Error("Exception logging an event" + ex.Message);
		}
	}

	private static LogFile GetLogger()
	{
		if (log != null)
		{
			return log;
		}
		if (Assembly.GetEntryAssembly() != null)
		{
			string path = ((LogDir != null) ? LogDir : "Events");
			log = new LogFile(Path.Combine(path, Assembly.GetEntryAssembly().GetName().Name), "log", 24);
		}
		return log;
	}
}
