using System;
using System.Globalization;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;

namespace TWC.Util;

public static class Toolbox
{
	public delegate bool HandlerRoutine(CtrlTypes CtrlType);

	public enum CtrlTypes
	{
		CTRL_C_EVENT = 0,
		CTRL_BREAK_EVENT = 1,
		CTRL_CLOSE_EVENT = 2,
		CTRL_LOGOFF_EVENT = 5,
		CTRL_SHUTDOWN_EVENT = 6
	}

	private static Random random;

	private static string root;

	private static string chars;

	static Toolbox()
	{
		random = new Random(Guid.NewGuid().GetHashCode());
		chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
		root = Directory.GetCurrentDirectory() + "\\";
	}

	public static void CopyStream(Stream readStream, Stream writeStream)
	{
		byte[] array = new byte[15360];
		while (true)
		{
			int num = readStream.Read(array, 0, array.Length);
			if (num == 0)
			{
				break;
			}
			writeStream.Write(array, 0, num);
		}
	}

	public static void CopyStream(Stream readStream, Stream writeStream, long numBytes)
	{
		long num = 0L;
		byte[] array = new byte[15360];
		do
		{
			long num2 = Math.Min(array.Length, numBytes - num);
			int num3 = readStream.Read(array, 0, (int)num2);
			if (num3 == 0)
			{
				break;
			}
			writeStream.Write(array, 0, num3);
			num += num3;
		}
		while (num != numBytes);
	}

	public static void SetRoot(string newRoot)
	{
		root = newRoot;
	}

	public static void RootFromAssembly()
	{
		root = Assembly.GetExecutingAssembly().Location;
		root = Path.GetDirectoryName(root) + "\\";
	}

	public static string GetFilePath(string fname)
	{
		if (Path.IsPathRooted(fname))
		{
			return fname;
		}
		return root + fname;
	}

	public static string GetTempFileName(string prefix)
	{
		return GetTempFileName("Data\\Temp\\", prefix);
	}

	public static string GetTempFileName(string path, string prefix)
	{
		return GetTempFileName(path, prefix, null);
	}

	public static string GetTempFileName(string path, string prefix, string suffix)
	{
		return GetTempFileName(path, prefix, 6, suffix);
	}

	public static string GetTempFileName(string path, string prefix, int numRandomChars)
	{
		return GetTempFileName(path, prefix, numRandomChars, null);
	}

	public static string GetTempFileName(string path, string prefix, int numRandomChars, string suffix)
	{
		using FileStream fileStream = GetTempFileStream(path, prefix, numRandomChars, suffix);
		return fileStream.Name;
	}

	public static FileStream GetTempFileStream(string prefix)
	{
		return GetTempFileStream("Data\\Temp\\", prefix);
	}

	public static FileStream GetTempFileStream(string path, string prefix)
	{
		return GetTempFileStream(path, prefix, null);
	}

	public static FileStream GetTempFileStream(string path, string prefix, string suffix)
	{
		return GetTempFileStream(path, prefix, 6, suffix);
	}

	public static FileStream GetTempFileStream(string path, string prefix, int numRandomChars)
	{
		return GetTempFileStream(path, prefix, numRandomChars, null);
	}

	public static FileStream GetTempFileStream(string path, string prefix, int numRandomChars, string suffix)
	{
		string value = GetFilePath(path) + '\\' + prefix;
		StringBuilder stringBuilder = new StringBuilder(260);
		while (true)
		{
			stringBuilder.Remove(0, stringBuilder.Length);
			stringBuilder.Append(value);
			for (int i = 0; i < numRandomChars; i++)
			{
				stringBuilder.Append(chars[random.Next(chars.Length - 1)]);
			}
			if (suffix != null)
			{
				stringBuilder.Append(suffix);
			}
			string path2 = stringBuilder.ToString();
			try
			{
				return new FileStream(path2, FileMode.CreateNew);
			}
			catch (IOException)
			{
				if (!File.Exists(path2))
				{
					throw;
				}
			}
		}
	}

	public static DirectoryInfo GetTempDirectory(string prefix)
	{
		return GetTempDirectory("Data\\Temp\\", prefix);
	}

	public static DirectoryInfo GetTempDirectory(string path, string prefix)
	{
		return GetTempDirectory(path, prefix, null);
	}

	public static DirectoryInfo GetTempDirectory(string path, string prefix, string suffix)
	{
		return GetTempDirectory(path, prefix, 6, suffix);
	}

	public static DirectoryInfo GetTempDirectory(string path, string prefix, int numRandomChars)
	{
		return GetTempDirectory(path, prefix, numRandomChars, null);
	}

	public static DirectoryInfo GetTempDirectory(string path, string prefix, int numRandomChars, string suffix)
	{
		string value = GetFilePath(path) + '\\' + prefix;
		StringBuilder stringBuilder = new StringBuilder(260);
		while (true)
		{
			stringBuilder.Remove(0, stringBuilder.Length);
			stringBuilder.Append(value);
			for (int i = 0; i < numRandomChars; i++)
			{
				stringBuilder.Append(chars[random.Next(chars.Length - 1)]);
			}
			if (suffix != null)
			{
				stringBuilder.Append(suffix);
			}
			string path2 = stringBuilder.ToString();
			try
			{
				return Directory.CreateDirectory(path2);
			}
			catch (IOException)
			{
				if (!Directory.Exists(path2))
				{
					throw;
				}
			}
		}
	}

	public static string GetShortPathName(string longName)
	{
		StringBuilder stringBuilder = new StringBuilder(256);
		int capacity = stringBuilder.Capacity;
		GetShortPathName(longName, stringBuilder, capacity);
		return stringBuilder.ToString();
	}

	public static DateTime StringToDateTime(string t, string fmt, bool isUTC)
	{
		if (!isUTC)
		{
			return DateTime.ParseExact(t, fmt, null);
		}
		return DateTime.ParseExact(t, fmt, null, DateTimeStyles.AssumeUniversal);
	}

	public static DateTime StringToDateTime(string t, string fmt, TimeZoneInfo tzi)
	{
		DateTime dateTime = DateTime.ParseExact(t, fmt, null);
		if (!tzi.Equals(TimeZoneInfo.Local))
		{
			return TimeZoneInfo.ConvertTime(dateTime, tzi, TimeZoneInfo.Local);
		}
		return dateTime;
	}

	public static DateTime StringToDateTimeUTC(string t, string fmt, TimeZoneInfo tzi)
	{
		if (tzi.Equals(TimeZoneInfo.Utc) && fmt.ToLower() == "epoch")
		{
			return new DateTime(1970, 1, 1, 0, 0, 0, DateTimeKind.Utc).AddSeconds(Convert.ToDouble(t));
		}
		DateTime dateTime = DateTime.ParseExact(t, fmt, null);
		if (!tzi.Equals(TimeZoneInfo.Utc))
		{
			return TimeZoneInfo.ConvertTime(dateTime, tzi, TimeZoneInfo.Utc);
		}
		return dateTime;
	}

	[DllImport("kernel32.dll", CharSet = CharSet.Auto, SetLastError = true)]
	private static extern int GetShortPathName(string longPath, [MarshalAs(UnmanagedType.LPTStr)] StringBuilder shortPath, [MarshalAs(UnmanagedType.U4)] int bufferLength);

	[DllImport("Kernel32")]
	public static extern bool SetConsoleCtrlHandler(HandlerRoutine Handler, bool Add);
}
