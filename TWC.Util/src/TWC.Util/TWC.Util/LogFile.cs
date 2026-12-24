using System;
using System.IO;
using System.Threading;
using System.Xml;

namespace TWC.Util;

public class LogFile
{
	private static string process;

	private object key = new object();

	private string baseName;

	private string extension;

	private string workFile;

	private string curFile;

	private XmlTextWriter writer;

	private int rotationsPerDay;

	private bool timestampEntry;

	private int[] rotationTimes;

	private int maxFileRotationRetries;

	public LogFile(string baseName, string extension, int rotationsPerDay, bool timestampEntry = true, string processName = "", int maxFileRotationRetries = 10)
	{
		Init(baseName, extension, rotationsPerDay, timestampEntry, processName, maxFileRotationRetries);
	}

	private void Init(string baseName, string extension, int rotationsPerDay, bool timestampEntry, string processName, int maxFileRotationRetries)
	{
		if (string.IsNullOrEmpty(extension))
		{
			throw new ArgumentException("extension must be provided", "extension");
		}
		this.baseName = baseName;
		this.extension = "." + extension;
		workFile = Toolbox.GetFilePath($"{this.baseName}{this.extension}");
		string directoryName = Path.GetDirectoryName(workFile);
		if (!Directory.Exists(directoryName))
		{
			Directory.CreateDirectory(directoryName);
		}
		int num = 86400;
		if (rotationsPerDay <= 1)
		{
			this.rotationsPerDay = 1;
			rotationTimes = new int[1] { num };
		}
		else
		{
			if (rotationsPerDay > num)
			{
				rotationsPerDay = num;
			}
			this.rotationsPerDay = rotationsPerDay;
			int num2 = num / rotationsPerDay;
			rotationTimes = new int[rotationsPerDay];
			for (int i = 0; i < rotationsPerDay - 1; i++)
			{
				rotationTimes[i] = (i + 1) * num2;
			}
			rotationTimes[rotationsPerDay - 1] = num;
		}
		this.timestampEntry = timestampEntry;
		process = processName;
		this.maxFileRotationRetries = maxFileRotationRetries;
	}

	public void Write(XmlDocument doc)
	{
		lock (key)
		{
			XmlTextWriter logWriter = GetLogWriter();
			if (timestampEntry)
			{
				doc.DocumentElement.SetAttribute("dateTime", DateTime.Now.ToString("M/dd/yyyy hh:mm:ss.fff tt"));
			}
			if (!string.IsNullOrEmpty(process))
			{
				doc.DocumentElement.SetAttribute("process", process);
			}
			doc.DocumentElement.WriteTo(logWriter);
			logWriter.WriteRaw("\0");
			logWriter.Flush();
		}
	}

	private XmlTextWriter GetLogWriter()
	{
		string text = BuildLogName();
		if (text == curFile)
		{
			return writer;
		}
		if (curFile != null)
		{
			writer.Close();
			RotateFile(workFile, curFile);
		}
		curFile = text;
		StreamWriter streamWriter = new StreamWriter(new FileStream(workFile, FileMode.OpenOrCreate, FileAccess.Write, FileShare.Read));
		streamWriter.BaseStream.Seek(0L, SeekOrigin.End);
		writer = new NoNamespaceXmlWriter(streamWriter);
		writer.Formatting = Formatting.Indented;
		return writer;
	}

	private int FindInterval(DateTime tm)
	{
		int result = 0;
		int num = tm.Hour * 60 * 60 + tm.Minute * 60 + tm.Second;
		for (int i = 0; i < rotationsPerDay; i++)
		{
			if (num < rotationTimes[i])
			{
				result = i;
				break;
			}
		}
		return result;
	}

	private string BuildLogName()
	{
		DateTime now = DateTime.Now;
		int dayOfWeek = (int)now.DayOfWeek;
		int num = FindInterval(now);
		string fname = $"{baseName}-{dayOfWeek}-{num}-of-{rotationsPerDay}{extension}";
		return Toolbox.GetFilePath(fname);
	}

	private void RotateFile(string src, string dst)
	{
		try
		{
			RetryWork("RotateFile", maxFileRotationRetries, (Exception ex2) => ex2.GetType().IsAssignableFrom(typeof(IOException)), delegate
			{
				File.Delete(dst);
				File.Move(src, dst);
			});
		}
		catch (LogFileRetriesException ex)
		{
			if (ex.ExceeededMaxRetries)
			{
				throw;
			}
			LogRetryAttempts(ex);
		}
	}

	private void LogRetryAttempts(LogFileRetriesException ex)
	{
		try
		{
			using StreamWriter streamWriter = new StreamWriter(workFile + ".Retries", append: true);
			streamWriter.WriteLine($"{DateTime.Now} : {ex.Message}");
		}
		catch
		{
		}
	}

	private void RetryWork(string activity, int maxRetries, Predicate<Exception> retryCheck, Action work, int minRetryDelay = 100, int maxRetryDelay = 1000)
	{
		Random random = new Random();
		int num = 0;
		bool flag;
		do
		{
			try
			{
				work();
				flag = true;
			}
			catch (Exception ex)
			{
				if (!retryCheck(ex))
				{
					throw;
				}
				if (num >= maxRetries)
				{
					bool exceededMaxRetries = true;
					Exception innerException = ex;
					throw new LogFileRetriesException(workFile, activity, num, exceededMaxRetries, innerException);
				}
				Thread.Sleep(random.Next(minRetryDelay, maxRetryDelay));
				flag = false;
				num++;
			}
		}
		while (!flag);
		if (num > 0)
		{
			throw new LogFileRetriesException(workFile, activity, num);
		}
	}
}
