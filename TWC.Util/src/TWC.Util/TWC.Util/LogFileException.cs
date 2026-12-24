using System;

namespace TWC.Util;

public class LogFileException : Exception
{
	public string Filename;

	public override string Message => $"LogFile, {Filename}, exception occurred";

	public LogFileException(string filename, Exception innerException)
		: base("", innerException)
	{
		Filename = filename;
	}
}
