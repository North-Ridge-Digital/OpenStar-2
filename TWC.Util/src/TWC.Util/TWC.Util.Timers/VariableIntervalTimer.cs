using System;
using System.Collections.Generic;
using System.Linq;
using TWC.Util.Logging;

namespace TWC.Util.Timers;

public class VariableIntervalTimer : AbstractTimer
{
	public class TimeOfDay : IComparable
	{
		private uint hour;

		private uint minute;

		private uint second;

		public uint Hour
		{
			get
			{
				return hour;
			}
			set
			{
				hour = value;
			}
		}

		public uint Minute
		{
			get
			{
				return minute;
			}
			set
			{
				minute = value;
			}
		}

		public uint Second
		{
			get
			{
				return second;
			}
			set
			{
				second = value;
			}
		}

		public TimeOfDay()
		{
		}

		public TimeOfDay(uint hour, uint min)
			: this(hour, min, 0u)
		{
		}

		public TimeOfDay(uint hour, uint min, uint second)
		{
			Hour = hour;
			Minute = min;
			Second = second;
		}

		public TimeOfDay(DateTime dt)
		{
			Hour = (uint)dt.Hour;
			Minute = (uint)dt.Minute;
			Second = (uint)dt.Second;
		}

		public static bool operator >(TimeOfDay tod1, TimeOfDay tod2)
		{
			return 1 == tod1.CompareTo(tod2);
		}

		public static bool operator <(TimeOfDay tod1, TimeOfDay tod2)
		{
			return -1 == tod1.CompareTo(tod2);
		}

		public static bool operator >=(TimeOfDay tod1, TimeOfDay tod2)
		{
			return -1 != tod1.CompareTo(tod2);
		}

		public static bool operator <=(TimeOfDay tod1, TimeOfDay tod2)
		{
			return 1 != tod1.CompareTo(tod2);
		}

		public override bool Equals(object obj)
		{
			TimeOfDay timeOfDay;
			if (obj is TimeOfDay && (timeOfDay = (TimeOfDay)obj) != null && Hour.CompareTo(timeOfDay.Hour) == 0 && Minute.CompareTo(timeOfDay.Minute) == 0)
			{
				return 0 == Second.CompareTo(timeOfDay.Second);
			}
			return false;
		}

		public override int GetHashCode()
		{
			return Hour.GetHashCode() * 3600 + Minute.GetHashCode() * 60 + Second.GetHashCode();
		}

		public int CompareTo(object obj)
		{
			if (!(obj is TimeOfDay))
			{
				throw new InvalidCastException("Not a valid TimeOfDay object.");
			}
			TimeOfDay timeOfDay = (TimeOfDay)obj;
			int result;
			if ((result = Hour.CompareTo(timeOfDay.Hour)) != 0)
			{
				return result;
			}
			if ((result = Minute.CompareTo(timeOfDay.Minute)) != 0)
			{
				return result;
			}
			return Second.CompareTo(timeOfDay.Second);
		}
	}

	private List<DayOfWeek> daysOfWeek;

	private List<TimeOfDay> timesOfDay;

	private DateTime currentFire = DateTime.Now;

	private DayOfWeek FirstDayOfWeek => daysOfWeek[0];

	private TimeOfDay FirstTimeOfDay => timesOfDay[0];

	[Obsolete("This constructor has been depreceated.")]
	public VariableIntervalTimer(List<object> SerializedDaysOfWeek, List<object> SerializedTimesOfDay)
	{
		base.Reschedulable = true;
		daysOfWeek = SerializedDaysOfWeek.ConvertAll(ObjectToDayOfWeek);
		timesOfDay = SerializedTimesOfDay.ConvertAll(ObjectToTimeOfDay);
		daysOfWeek.Sort();
		timesOfDay.Sort();
		base.Description = BuildDescription(daysOfWeek, timesOfDay);
	}

	public VariableIntervalTimer(List<DayOfWeek> daysOfWeek, List<TimeOfDay> timesOfDay)
	{
		base.Reschedulable = true;
		this.daysOfWeek = daysOfWeek;
		this.timesOfDay = timesOfDay;
		daysOfWeek.Sort();
		timesOfDay.Sort();
		base.Description = BuildDescription(daysOfWeek, timesOfDay);
	}

	private DateTime GetNextFire(DateTime now)
	{
		IEnumerable<DayOfWeek> source = daysOfWeek.Where((DayOfWeek dow) => dow >= now.DayOfWeek);
		if (source.Count() == 0)
		{
			return MakeNextFire(now.AddDays(7.0), FirstDayOfWeek, FirstTimeOfDay);
		}
		if (source.ElementAt(0) != now.DayOfWeek)
		{
			return MakeNextFire(now, source.ElementAt(0), FirstTimeOfDay);
		}
		TimeOfDay todNow = new TimeOfDay(now);
		IEnumerable<TimeOfDay> source2 = timesOfDay.Where((TimeOfDay tod) => tod > todNow);
		if (source2.Count() > 0)
		{
			return MakeNextFire(now, source2.ElementAt(0));
		}
		if (source.Count() > 1)
		{
			return MakeNextFire(now, source.ElementAt(1), FirstTimeOfDay);
		}
		return MakeNextFire(now.AddDays(7.0), FirstDayOfWeek, FirstTimeOfDay);
	}

	protected override void Schedule()
	{
		DateTime now = DateTime.Now;
		DateTime nextFire = GetNextFire(now);
		while (nextFire == currentFire)
		{
			Log.Debug("Variable Interval Timer woke up early. Looking for next valid time. (Expected: {0} Actual: {1} NextFire: {2})", currentFire, now, nextFire);
			nextFire = GetNextFire(nextFire);
		}
		base.Interval = (nextFire - now).TotalMilliseconds;
		currentFire = nextFire;
	}

	private static DayOfWeek ObjectToDayOfWeek(object obj)
	{
		return (DayOfWeek)obj;
	}

	private static TimeOfDay ObjectToTimeOfDay(object obj)
	{
		return (TimeOfDay)obj;
	}

	private static string BuildDescription(List<DayOfWeek> DaysOfWeek, List<TimeOfDay> TimesOfDay)
	{
		string text = "";
		foreach (TimeOfDay item in TimesOfDay)
		{
			text = ((TimesOfDay.IndexOf(item) != 0) ? ((TimesOfDay.IndexOf(item) != TimesOfDay.Count - 1) ? (text + ", ") : (text + " and ")) : (text + " At "));
			text += $"{new DateTime(DateTime.MinValue.Year, DateTime.MinValue.Month, DateTime.MinValue.Day, (int)item.Hour, (int)item.Minute, (int)item.Second):t}";
		}
		foreach (DayOfWeek item2 in DaysOfWeek)
		{
			text = ((DaysOfWeek.IndexOf(item2) != 0) ? ((DaysOfWeek.IndexOf(item2) != DaysOfWeek.Count - 1) ? (text + ", ") : (text + " and ")) : (text + " on "));
			text += item2;
		}
		return text;
	}

	protected static DateTime MakeNextFire(DateTime now, DayOfWeek dow, TimeOfDay tod)
	{
		return MakeNextFire(now.AddDays(dow - now.DayOfWeek), tod);
	}

	protected static DateTime MakeNextFire(DateTime date, TimeOfDay tod)
	{
		return new DateTime(date.Year, date.Month, date.Day, (int)tod.Hour, (int)tod.Minute, (int)tod.Second, 0, date.Kind);
	}

	protected static int CompareTimes(TimeOfDay tod, DateTime dt)
	{
		return tod.CompareTo(new TimeOfDay(dt));
	}
}
