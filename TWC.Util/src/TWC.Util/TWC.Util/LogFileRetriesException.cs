using System;

namespace TWC.Util;

public class LogFileRetriesException : LogFileException
{
	public int NbrRetries;

	public bool ExceeededMaxRetries;

	public string Activity;

	public override string Message
	{
		get
		{
			if (!ExceeededMaxRetries)
			{
				return $"LogFile, {Filename}, Succeed {Activity}, but it took {NbrRetries} retries";
			}
			return $"LogFile, {Filename}, Failed {Activity} after {NbrRetries} retries";
		}
	}

	public LogFileRetriesException(string filename, string activity, int nbrRetries, bool exceededMaxRetries = false, Exception innerException = null)
		: base(filename, innerException)
	{
		Activity = activity;
		NbrRetries = nbrRetries;
		ExceeededMaxRetries = exceededMaxRetries;
	}
}
