using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.IO;
using System.Threading;
using System.Xml;
using System.Xml.Serialization;
using TWC.Util.Configuration.Logging;
using TWC.Util.Logging;

namespace TWC.Util.Configuration;

public class Config
{
	[XmlArrayItem(typeof(TWC.Util.Configuration.Logging.LogFileLogHandler))]
	[Description("List of Log Handlers")]
	[XmlArrayItem(typeof(TWC.Util.Configuration.Logging.ConsoleLogHandler))]
	[XmlArrayItem(typeof(TWC.Util.Configuration.Logging.DebugLogHandler))]
	[XmlArrayItem(typeof(TWC.Util.Configuration.Logging.ErrorFloodHandler))]
	[XmlArrayItem(typeof(TWC.Util.Configuration.Logging.UdpSendLogHandler))]
	[XmlArrayItem(typeof(TWC.Util.Configuration.Logging.SMTPLogHandler))]
	[XmlArrayItem(typeof(TWC.Util.Configuration.Logging.FilteredLogHandler))]
	[Browsable(false)]
	[Category("Logging")]
	public List<LogHandler> LogHandlers { get; set; }

	[Description("The log level for the process.  Log entries below this level are not logged.")]
	[Category("Logging")]
	public Log.EntryType LogLevel { get; set; }

	[Category("Logging")]
	[Description("The mode by which the logger processes errors (Continue = swallows exceptions OR ThrowsExceptions (DEFAULT).")]
	public Log.ErrorProcessingMode LogErrorProcessingMode { get; set; }

	[Category("Logging")]
	[Description("Specifies that a timestamp will be applied to each log entry (Default=true)")]
	public bool LogIncludeTimeStampEntry { get; set; }

	[Category("Logging")]
	[Description("Specifies that a Process will be applied to each log entry (Default=true)")]
	public bool LogIncludeProcessEntry { get; set; }

	[Category("Logging")]
	[Description("Specifies that a Thread will be applied to each log entry (Default=false)")]
	public bool LogIncludeThreadEntry { get; set; }

	[Category("Logging")]
	[Description("Specifies that logging will be performed asynchronously (Default=false)")]
	public bool AsynchronousLogging { get; set; }

	[Description("The threading priority by which aysnchronous logging will be done (DEFAULT=BelowNormal).")]
	[Category("Logging")]
	public ThreadPriority AsynchronousLoggingPriority { get; set; }

	[Category("Logging")]
	[Description("The option for dealing with enqueue requests when asynchronous queue is full (Drop or Block) (DEFAULT=Drop).")]
	public AsynchronousLogWriter.QueueFullProcessingOption AsynchronousQueueFullProcessingOption { get; set; }

	[Category("Logging")]
	[Description("The option for dealing with enqueue requests when asynchronous queue is full (Drop or Block) (DEFAULT=Drop).")]
	public int AsynchronousQueueDepthLimit { get; set; }

	public void DoConfiguration()
	{
		ConfigureLogging();
		Configure();
	}

	public static void ProcessConfig(string fileName, Type configType)
	{
		using Stream stream = File.OpenRead(fileName);
		XmlSerializer xmlSerializer = new XmlSerializer(configType);
		Config config = (Config)xmlSerializer.Deserialize(stream);
		config.DoConfiguration();
	}

	public static void ProcessConfig(string mainFileName, string mergeFileName, Type configType)
	{
		XmlDocument xmlDocument = new XmlDocument();
		XmlDocument xmlDocument2 = new XmlDocument();
		xmlDocument.Load(mainFileName);
		xmlDocument2.Load(mergeFileName);
		foreach (XmlNode childNode in xmlDocument2.DocumentElement.ChildNodes)
		{
			if (childNode.NodeType == XmlNodeType.Element)
			{
				XmlNode xmlNode2 = xmlDocument.DocumentElement.SelectSingleNode(childNode.Name);
				if (xmlNode2 != null)
				{
					xmlDocument.DocumentElement.ReplaceChild(xmlDocument.ImportNode(childNode, deep: true), xmlNode2);
				}
				else
				{
					xmlDocument.DocumentElement.AppendChild(xmlDocument.ImportNode(childNode, deep: true));
				}
			}
		}
		using XmlReader xmlReader = new XmlNodeReader(xmlDocument);
		XmlSerializer xmlSerializer = new XmlSerializer(configType);
		Config config = (Config)xmlSerializer.Deserialize(xmlReader);
		config.DoConfiguration();
	}

	protected virtual void ConfigureLogging()
	{
		Log.SetLogLevel(LogLevel);
		Log.SetErrorProcessingMode(LogErrorProcessingMode);
		Log.SetTimeStampEntry(LogIncludeTimeStampEntry);
		Log.SetProcessEntry(LogIncludeProcessEntry);
		Log.SetThreadEntry(LogIncludeThreadEntry);
		if (AsynchronousLogging)
		{
			AsynchronousLogWriter.QueueFullProcessingOption asynchronousQueueFullProcessingOption = AsynchronousQueueFullProcessingOption;
			int asynchronousQueueDepthLimit = AsynchronousQueueDepthLimit;
			Log.EnableAsynchWrites(AsynchronousLoggingPriority, asynchronousQueueDepthLimit, asynchronousQueueFullProcessingOption);
		}
		else
		{
			Log.DisableAsynchWrites();
		}
		foreach (LogHandler logHandler in LogHandlers)
		{
			Log.AddHandler(logHandler.Make());
		}
	}

	protected virtual void Configure()
	{
	}

	public Config()
	{
		LogHandlers = new List<LogHandler>();
		LogErrorProcessingMode = Log.ErrorProcessingMode.ThrowException;
		LogIncludeTimeStampEntry = true;
		LogIncludeProcessEntry = true;
		LogIncludeThreadEntry = false;
		AsynchronousLogging = false;
		AsynchronousLoggingPriority = ThreadPriority.BelowNormal;
		AsynchronousQueueFullProcessingOption = AsynchronousLogWriter.QueueFullProcessingOption.Drop;
		AsynchronousQueueDepthLimit = 10000;
	}
}
