using System;
using TWC.Util.Logging;

namespace TWC.SE.Util;

public class DataFormat
{
	static DataFormat()
	{
	}

	public static DateTime UnixTimeToDateTime(uint timet)
	{
		long fileTime = 10000000L * (long)timet + 116444736000000000L;
		return DateTime.FromFileTimeUtc(fileTime);
	}

	public static uint DateTimeToUnixTime(DateTime dt, bool isutc)
	{
		long num = 0L;
		num = ((!isutc) ? dt.ToFileTime() : dt.ToFileTimeUtc());
		num -= 116444736000000000L;
		num /= 10000000;
		return (uint)num;
	}

	public static uint TicksToUnixTime(long ticks, bool isutc)
	{
		DateTime dt = new DateTime(ticks);
		return DateTimeToUnixTime(dt, isutc);
	}

	public static string DateTimeToUnixTimeString(string t, bool isUTC, string fmt)
	{
		return DateTimeToUnixTimeString(t, isUTC, fmt, 0);
	}

	public static string DateTimeToUnixTimeString(string t, bool isUTC, string fmt, int offset)
	{
		DateTime dt = StringToDateTime(t, fmt, isUTC);
		string text = "";
		if (offset == 0)
		{
			return DateTimeToUnixTime(dt, isUTC).ToString();
		}
		return DateTimeToUnixTime(dt.AddSeconds(offset), isUTC).ToString();
	}

	protected static DateTime StringToDateTime(string t, string fmt, bool isUTC)
	{
		DateTime dateTime = default(DateTime);
		dateTime = ((!isUTC) ? DateTime.Now : DateTime.UtcNow);
		DateTime result = dateTime;
		try
		{
			int year = extract_(t, fmt, "YYYY", dateTime.Year);
			int month = extract_(t, fmt, "MM", dateTime.Month);
			int day = extract_(t, fmt, "DD", dateTime.Day);
			int hour = extract_(t, fmt, "hh", dateTime.Hour);
			int minute = extract_(t, fmt, "mm", dateTime.Minute);
			int second = extract_(t, fmt, "ss", dateTime.Second);
			result = ((!isUTC) ? new DateTime(year, month, day, hour, minute, second, DateTimeKind.Local) : new DateTime(year, month, day, hour, minute, second, DateTimeKind.Utc));
		}
		catch (Exception ex)
		{
			Log.Warning("Invalid date format: {0}", ex.Message);
		}
		return result;
	}

	private static int extract_(string time, string format, string part, int dflt)
	{
		int num = format.IndexOf(part);
		if (num == -1)
		{
			return dflt;
		}
		return Convert.ToInt32(time.Substring(num, part.Length));
	}
}
