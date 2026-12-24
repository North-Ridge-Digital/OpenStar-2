#define TRACE
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;
using System.Reflection;
using System.Text;
using System.Threading;
using System.Xml;

namespace TWC.Util.Logging;

public class Log
{
	public delegate bool LogEntryWriter(EntryType type, XmlDocument doc);

	public enum EntryType
	{
		Debug,
		Info,
		Warning,
		Error
	}

	public enum ErrorProcessingMode
	{
		ThrowException,
		Continue
	}

	public interface IHandler
	{
		EntryType LogLevel { get; set; }

		bool UseForLogFailures { get; set; }

		void Write(XmlDocument doc);

		bool WillLogEntry(EntryType level);
	}

	public delegate string GenLogText();

	private const int LOG_SHUTDOWN_FLUSH_TIMEOUT = 2000;

	private static readonly List<IHandler> handlers;

	private static IHandler defaultHandler;

	private static EntryType logLevel;

	private static ErrorProcessingMode errorProcessingMode;

	private static bool timeStampEntry;

	private static bool processEntry;

	private static bool threadEntry;

	private static string processName;

	private static object writeToHandlersLocker;

	private static LogEntryWriter writeToHandlers;

	private static AsynchronousLogWriter asynchLogWriter;

	private static IHandler logFailureLogHandler;

	private static bool requestedAsyncLoggingShutdown;

	private static object asyncLoggingShutdownLocker;

	[ThreadStatic]
	private static string threadName;

	public static IHandler DefaultHandler
	{
		get
		{
			return defaultHandler;
		}
		set
		{
			if (defaultHandler != null)
			{
				RemoveHandler(defaultHandler);
			}
			defaultHandler = value;
			AddHandler(defaultHandler);
		}
	}

	public static bool AsynchWritesAreEnabled => asynchLogWriter != null;

	public static void RestoreDefaults()
	{
		AsyncWaitTillDone();
		DisableAsynchWrites();
		requestedAsyncLoggingShutdown = false;
		ClearHandlers();
		SetLogLevel(EntryType.Info);
		SetErrorProcessingMode(ErrorProcessingMode.ThrowException);
		SetTimeStampEntry(includeTimeStampEntry: true);
		SetProcessEntry(includeProcessEntry: true);
		SetThreadEntry(includeThreadEntry: false);
	}

	public static void AddHandler(IHandler handler)
	{
		if (handler != null)
		{
			lock (handlers)
			{
				handlers.Add(handler);
			}
			if (handler.UseForLogFailures)
			{
				logFailureLogHandler = handler;
			}
		}
	}

	public static void RemoveHandler(IHandler handler)
	{
		lock (handlers)
		{
			handlers.Remove(handler);
		}
	}

	public static void ClearHandlers()
	{
		lock (handlers)
		{
			handlers.Clear();
			if (defaultHandler != null)
			{
				handlers.Add(defaultHandler);
			}
		}
	}

	protected static XmlDocument MakeEmptyLogEntry(EntryType type)
	{
		XmlDocument xmlDocument = new XmlDocument();
		xmlDocument.AppendChild(xmlDocument.CreateElement(type.ToString()));
		if (timeStampEntry)
		{
			xmlDocument.DocumentElement.SetAttribute("dateTime", DateTime.Now.ToString("M/dd/yyyy hh:mm:ss.fff tt"));
		}
		if (processEntry && !string.IsNullOrEmpty(processName))
		{
			xmlDocument.DocumentElement.SetAttribute("process", processName);
		}
		if (threadEntry)
		{
			if (threadName == null)
			{
				threadName = Thread.CurrentThread.ManagedThreadId.ToString();
				if (!string.IsNullOrEmpty(Thread.CurrentThread.Name))
				{
					threadName = Thread.CurrentThread.Name + "(" + threadName + ")";
				}
			}
			xmlDocument.DocumentElement.SetAttribute("thread", threadName);
		}
		return xmlDocument;
	}

	public static void Write(EntryType type, XmlDocument doc)
	{
		if (WillLogEntry(type))
		{
			XmlDocument xmlDocument = MakeEmptyLogEntry(type);
			xmlDocument.DocumentElement.AppendChild(xmlDocument.ImportNode(doc.DocumentElement, deep: true));
			lock (writeToHandlers)
			{
				writeToHandlers(type, xmlDocument);
			}
		}
	}

	public static void Write(EntryType type, string format, params object[] args)
	{
		if (WillLogEntry(type))
		{
			XmlDocument xmlDocument = MakeEmptyLogEntry(type);
			xmlDocument.DocumentElement.InnerText = string.Format(format, args);
			lock (writeToHandlers)
			{
				writeToHandlers(type, xmlDocument);
			}
		}
	}

	public static void Debug(Exception e)
	{
		if (WillLogEntry(EntryType.Debug))
		{
			StringBuilder stringBuilder = new StringBuilder();
			stringBuilder.AppendLine("Exception type: " + e.GetType());
			stringBuilder.AppendLine(e.Message);
			if (!e.GetBaseException().GetType().Equals(e.GetType()))
			{
				stringBuilder.AppendLine("Base Exception: " + e.GetBaseException());
			}
			do
			{
				stringBuilder.AppendLine(e.StackTrace);
				e = e.InnerException;
			}
			while (e != null);
			Write(EntryType.Debug, stringBuilder.ToString());
		}
	}

	public static void Debug(XmlDocument doc)
	{
		Write(EntryType.Debug, doc);
	}

	public static void Error(XmlDocument doc)
	{
		Write(EntryType.Error, doc);
	}

	public static void Warning(XmlDocument doc)
	{
		Write(EntryType.Warning, doc);
	}

	public static void Info(XmlDocument doc)
	{
		Write(EntryType.Info, doc);
	}

	public static void Debug(string format, params object[] arg)
	{
		Write(EntryType.Debug, format, arg);
	}

	public static void Error(string format, params object[] arg)
	{
		Write(EntryType.Error, format, arg);
	}

	public static void Warning(string format, params object[] arg)
	{
		Write(EntryType.Warning, format, arg);
	}

	public static void Info(string format, params object[] arg)
	{
		Write(EntryType.Info, format, arg);
	}

	public static void Write(EntryType type, GenLogText generator)
	{
		if (WillLogEntry(type))
		{
			Write(type, generator());
		}
	}

	public static void Debug(GenLogText generator)
	{
		Write(EntryType.Debug, generator);
	}

	public static void Info(GenLogText generator)
	{
		Write(EntryType.Info, generator);
	}

	public static void Warning(GenLogText generator)
	{
		Write(EntryType.Warning, generator);
	}

	public static void Error(GenLogText generator)
	{
		Write(EntryType.Error, generator);
	}

	public static void SetLogLevel(EntryType level)
	{
		logLevel = level;
	}

	public static bool WillLogEntry(EntryType level)
	{
		return level >= logLevel;
	}

	public static void SetErrorProcessingMode(ErrorProcessingMode mode)
	{
		errorProcessingMode = mode;
	}

	public static void EnableAsynchWrites(ThreadPriority priority = ThreadPriority.BelowNormal, int queueDepthLimit = 10000, AsynchronousLogWriter.QueueFullProcessingOption queueFullProcessingOption = AsynchronousLogWriter.QueueFullProcessingOption.Drop, Action cancelCallback = null)
	{
		asynchLogWriter = new AsynchronousLogWriter(WriteToHandlers_, priority, queueDepthLimit, queueFullProcessingOption);
		SetWriteToHandlers(asynchLogWriter.EnqueueLogEntry);
		asynchLogWriter.Start(cancelCallback);
	}

	private static void SetWriteToHandlers(LogEntryWriter writer)
	{
		lock (writeToHandlersLocker)
		{
			writeToHandlers = writer;
		}
	}

	public static void DisableAsynchWrites()
	{
		if (AsynchWritesAreEnabled)
		{
			lock (writeToHandlers)
			{
				asynchLogWriter.Close();
				asynchLogWriter = null;
				SetWriteToHandlers(WriteToHandlers_);
			}
		}
	}

	public static void SetTimeStampEntry(bool includeTimeStampEntry)
	{
		timeStampEntry = includeTimeStampEntry;
	}

	public static void SetProcessEntry(bool includeProcessEntry)
	{
		processEntry = includeProcessEntry;
		if (processEntry)
		{
			processName = GetProcessName();
		}
	}

	public static void SetThreadEntry(bool includeThreadEntry)
	{
		threadEntry = includeThreadEntry;
	}

	static Log()
	{
		handlers = new List<IHandler>();
		defaultHandler = null;
		logLevel = EntryType.Info;
		errorProcessingMode = ErrorProcessingMode.ThrowException;
		timeStampEntry = true;
		processEntry = true;
		threadEntry = false;
		processName = "Undetermined";
		writeToHandlersLocker = new object();
		logFailureLogHandler = null;
		requestedAsyncLoggingShutdown = false;
		asyncLoggingShutdownLocker = new object();
		threadName = null;
		SetProcessEntry(processEntry);
		SetWriteToHandlers(WriteToHandlers_);
	}

	public static string GetProcessName()
	{
		if (Assembly.GetEntryAssembly() != null)
		{
			return Assembly.GetEntryAssembly().GetName().Name;
		}
		if (Process.GetCurrentProcess() != null)
		{
			return Process.GetCurrentProcess().ProcessName;
		}
		return "Undetermined";
	}

	private static bool WriteToHandlers_(EntryType type, XmlDocument doc)
	{
		bool flag = false;
		lock (handlers)
		{
			foreach (IHandler item in handlers.Where((IHandler h) => h.WillLogEntry(type)))
			{
				switch (errorProcessingMode)
				{
				case ErrorProcessingMode.Continue:
					try
					{
						item.Write(doc);
					}
					catch (Exception ex)
					{
						ReportLoggingFailure(item, ex, doc);
						flag = true;
					}
					break;
				default:
					item.Write(doc);
					break;
				}
			}
		}
		return !flag;
	}

	private static void ReportLoggingFailure(IHandler handler, Exception ex, XmlDocument doc)
	{
		Trace.TraceError("{0}: Log Handle Failure in Write(doc)\r\nException: {1}\r\nWhere doc = {2}", handler.GetType().Name, ex, doc.OuterXml);
		if (logFailureLogHandler != null && logFailureLogHandler != handler)
		{
			try
			{
				XmlDocument xmlDocument = MakeEmptyLogEntry(EntryType.Error);
				XmlElement xmlElement = xmlDocument.CreateElement("Handler");
				xmlElement.InnerText = handler.GetType().Name;
				XmlElement xmlElement2 = xmlDocument.CreateElement("LoggingError");
				xmlElement2.InnerText = ex.ToString();
				XmlElement xmlElement3 = xmlDocument.CreateElement("FailedEntry");
				xmlElement3.AppendChild(xmlDocument.ImportNode(doc.DocumentElement, deep: true));
				xmlDocument.DocumentElement.AppendChild(xmlElement);
				xmlDocument.DocumentElement.AppendChild(xmlElement2);
				xmlDocument.DocumentElement.AppendChild(xmlElement3);
				logFailureLogHandler.Write(xmlDocument);
			}
			catch
			{
			}
		}
	}

	public static void AsyncStop(bool immediateStop = true)
	{
		if (AsynchWritesAreEnabled)
		{
			asynchLogWriter.Stop((!immediateStop) ? AsynchronousLogWriter.StopMethod.FlushAndStop : AsynchronousLogWriter.StopMethod.ImmediateStop);
		}
	}

	public static bool AsyncWaitTillDone(int timeoutms = 0)
	{
		if (AsynchWritesAreEnabled)
		{
			return asynchLogWriter.WaitTillDone(timeoutms);
		}
		return true;
	}

	public static bool ShutdownAsyncLogging(int shutdownTimeout = 2000)
	{
		bool flag = true;
		lock (asyncLoggingShutdownLocker)
		{
			if (!requestedAsyncLoggingShutdown)
			{
				requestedAsyncLoggingShutdown = true;
				if (AsynchWritesAreEnabled)
				{
					Debug("Async Logging: Shutdown - Requesting flush and wait (max wait {0} secs))", 2);
					bool immediateStop = false;
					AsyncStop(immediateStop);
					flag = AsyncWaitTillDone(shutdownTimeout);
					DisableAsynchWrites();
					if (flag)
					{
						Info("Async Logging: Async Log queue flushed and async thread stopped.");
					}
					else
					{
						Info("Async Logging: Async Log queue flush did not complete before {0} sec timeout.", 2000);
					}
					Info("Async Logging: Switched to Synchronous Logging");
				}
				else
				{
					Debug("Non-Async Logging Shutdown: Nothing to do");
				}
			}
		}
		return flag;
	}

	public static T EnumParse<T>(string s) where T : struct
	{
		return EnumParse<T>(s, null);
	}

	public static T EnumParse<T>(string s, T? dflt) where T : struct
	{
		try
		{
			return (T)Enum.Parse(typeof(T), s);
		}
		catch
		{
			if (dflt.HasValue)
			{
				return dflt.Value;
			}
			throw new ArgumentException($"Enum value '{typeof(T).Name} for Enum Type {s} is not valid");
		}
	}
}
