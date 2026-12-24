using System;
using System.Globalization;

namespace TWC.Util;

public struct DateTimeFrames
{
	private DateTime dt;

	public DateTime DateTime
	{
		get
		{
			return dt;
		}
		set
		{
			dt = value;
		}
	}

	public uint Frames => (uint)((double)dt.Millisecond * 29.97 / 1000.0 + 0.5);

	public string Time => string.Format("{0}:{1}", dt.ToString("HH:mm:ss"), Frames.ToString("00"));

	public string Date => dt.Date.ToString("MM/dd/yyyy");

	public DateTimeFrames(string s)
	{
		this = Parse(s);
	}

	public DateTimeFrames(DateTime dt)
	{
		this.dt = dt;
	}

	public DateTimeFrames(DateTime dt, uint frames)
	{
		this.dt = dt.AddMilliseconds((double)frames * 1000.0 / 29.97 - (double)dt.Millisecond);
	}

	public DateTimeFrames Add(TimeSpan ts)
	{
		DateTimeFrames result = default(DateTimeFrames);
		result.dt = dt;
		result.dt.Add(ts);
		return result;
	}

	public DateTimeFrames AddSeconds(long seconds)
	{
		DateTimeFrames result = default(DateTimeFrames);
		result.dt = dt;
		result.dt = result.dt.AddSeconds(seconds);
		return result;
	}

	public DateTimeFrames AddFrames(long frames)
	{
		DateTimeFrames result = default(DateTimeFrames);
		result.dt = dt;
		result.dt = result.dt.AddMilliseconds((double)frames * 1000.0 / 29.97);
		return result;
	}

	public static DateTimeFrames Parse(string s)
	{
		try
		{
			int num = s.LastIndexOf(':');
			uint frames = Convert.ToUInt32(s.Substring(num + 1, 2));
			string s2 = s.Remove(num);
			DateTime dateTime = DateTime.ParseExact(s2, "MM/dd/yyyy HH:mm:ss", null, DateTimeStyles.AdjustToUniversal | DateTimeStyles.AssumeUniversal);
			return new DateTimeFrames(dateTime, frames);
		}
		catch (Exception arg)
		{
			throw new FormatException($"String not in format MM/dd/yyyy HH:mm:ss:ff. Error {arg}");
		}
	}

	public override string ToString()
	{
		return string.Format("{0}:{1}", dt.ToString("MM/dd/yyyy HH:mm:ss"), Frames.ToString("00"));
	}

	public string ToShortString()
	{
		return $"{dt.Hour:D2}:{dt.Minute:D2}:{dt.Second:D2}:{Frames:D2}";
	}

	public static bool operator ==(DateTimeFrames d1, DateTimeFrames d2)
	{
		if (object.ReferenceEquals(d1, d2))
		{
			return true;
		}
		if ((object)d1 == null || (object)d2 == null)
		{
			return false;
		}
		if (d1.DateTime != d2.DateTime)
		{
			return false;
		}
		if (d1.Frames != d2.Frames)
		{
			return false;
		}
		return true;
	}

	public static bool operator !=(DateTimeFrames d1, DateTimeFrames d2)
	{
		return !(d1 == d2);
	}

	public override int GetHashCode()
	{
		return base.GetHashCode();
	}

	public override bool Equals(object o)
	{
		return this == (DateTimeFrames)o;
	}

	public static bool operator <(DateTimeFrames lhs, DateTimeFrames rhs)
	{
		if (lhs == rhs)
		{
			return false;
		}
		if (lhs.DateTime > rhs.DateTime)
		{
			return false;
		}
		return true;
	}

	public static bool operator <=(DateTimeFrames lhs, DateTimeFrames rhs)
	{
		if (lhs == rhs)
		{
			return true;
		}
		return lhs < rhs;
	}

	public static bool operator >(DateTimeFrames lhs, DateTimeFrames rhs)
	{
		if (lhs == rhs)
		{
			return false;
		}
		if (lhs.DateTime < rhs.DateTime)
		{
			return false;
		}
		return true;
	}

	public static bool operator >=(DateTimeFrames lhs, DateTimeFrames rhs)
	{
		if (lhs == rhs)
		{
			return true;
		}
		return lhs > rhs;
	}

	public static long operator -(DateTimeFrames lhs, DateTimeFrames rhs)
	{
		double num = 0.0;
		num = (lhs.DateTime - rhs.DateTime).TotalMilliseconds * 29.97 / 1000.0;
		num = ((!(num > 0.0)) ? (num - 0.5) : (num + 0.5));
		return (long)num;
	}
}
