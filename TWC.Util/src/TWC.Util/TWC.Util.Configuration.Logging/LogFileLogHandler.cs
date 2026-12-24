using System;
using System.ComponentModel;
using System.IO;
using TWC.Util.Logging;

namespace TWC.Util.Configuration.Logging;

[Description("Sends log to a log file.")]
public class LogFileLogHandler : LogHandler
{
	private string baseFolder;

	private string fileBaseName;

	private string fileExt;

	private int rotPerDay = 1;

	private int rotationMaxRetries = 10;

	[Description("Base folder name. Using this overrides FileBaseName and sets up a log folder based on the process name of the logger. If not an absolute path, then this is relative to the Host installation directory.")]
	public string BaseFolder
	{
		get
		{
			return baseFolder;
		}
		set
		{
			baseFolder = value;
		}
	}

	[Description("Base file name. Is used in lieu of a BaseFolder setting. It can include directory and filename prefix.  If not an absolute path, then this is relative to the Host installation directory.")]
	public string FileBaseName
	{
		get
		{
			return fileBaseName;
		}
		set
		{
			fileBaseName = value;
		}
	}

	[Description("The file extension of the log file.")]
	public string FileExtension
	{
		get
		{
			return fileExt;
		}
		set
		{
			fileExt = value;
		}
	}

	[Description("The number of times to rotate the log file per day (1 = daily, 24 = hourly).")]
	public int RotationsPerDay
	{
		get
		{
			return rotPerDay;
		}
		set
		{
			rotPerDay = value;
		}
	}

	[Description("The maximum number of retry efforts to rotate a log file if it is access locked (Default: 10).")]
	public int RotationMaxRetries
	{
		get
		{
			return rotationMaxRetries;
		}
		set
		{
			rotationMaxRetries = value;
		}
	}

	public override Log.IHandler Make()
	{
		if (!string.IsNullOrEmpty(fileBaseName) && !string.IsNullOrEmpty(baseFolder))
		{
			throw new ArgumentException("File Log Handler Configuration Error: Can not specify both FileBaseName and BaseFolder");
		}
		if (!string.IsNullOrEmpty(baseFolder))
		{
			string processName = Log.GetProcessName();
			fileBaseName = Path.Combine(BaseFolder, processName);
		}
		return Make(new TWC.Util.Logging.LogFileLogHandler(fileBaseName, fileExt, rotPerDay, rotationMaxRetries));
	}
}
