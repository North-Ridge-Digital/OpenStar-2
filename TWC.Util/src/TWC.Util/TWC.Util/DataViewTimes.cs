using System;
using System.Collections.Generic;

namespace TWC.Util;

public class DataViewTimes
{
	private enum TimePeriods
	{
		DayMinusOne,
		DayPlusZero,
		DayPlusOne,
		DayPlusTwo,
		DayPlusThree,
		DayPlusFour,
		DayPlusFive,
		DayPlusSix,
		DayPlusSeven,
		DayPlusEight,
		DayPlusNine,
		DayNameMinusOne,
		DayNamePlusZero,
		DayNamePlusOne,
		DayNamePlusTwo,
		DayNamePlusThree,
		DayNamePlusFour,
		DayNamePlusFive,
		DayNamePlusSix,
		DayNamePlusSeven,
		DayNamePlusEight,
		DayNamePlusNine,
		FirstSunday,
		FirstMonday,
		FirstTuesday,
		FirstWednesday,
		FirstThursday,
		FirstFriday,
		FirstSaturday,
		SecondSunday,
		SecondMonday,
		SecondTuesday,
		SecondWednesday,
		SecondThursday,
		SecondFriday,
		SecondSaturday,
		HourPlusZero,
		HourPlusOne,
		HourPlusTwo,
		HourPlusThree,
		HourPlusFour,
		HourPlusFive,
		HourPlusSix,
		HourPlusSeven,
		HourPlusEight,
		HourPlusNine,
		HourPlusTen,
		HourPlusEleven,
		HourPlusTwelve,
		HourPlusThirteen,
		HourPlusFourteen,
		HourPlusFifteen,
		HourPlusSixteen,
		HourPlusSeventeen,
		HourPlusEightteen,
		HourPlusNineteen,
		HourPlusTwenty,
		HourPlusTwentyOne,
		HourPlusTwentyTwo,
		HourPlusTwentyThree,
		HourPlusTwentyFour,
		HourPlusTwentyFive,
		HourPlusTwentySix,
		HourPlusTwentySeven,
		HourPlusTwentyEight,
		HourPlusTwentyNine,
		HourPlusThirty,
		HourPlusThirtyOne,
		HourPlusThirtyTwo,
		HourPlusThirtyThree,
		HourPlusThirtyFour,
		HourPlusThirtyFive,
		HourPlusThirtySix,
		HourPlusThirtySeven,
		HourPlusThirtyEight,
		HourPlusThirtyNine,
		HourPlusForty,
		HourPlusFortyOne,
		HourPlusFortyTwo,
		HourPlusFortyThree,
		HourPlusFortyFour,
		HourPlusFortyFive,
		HourPlusFortySix,
		HourPlusFortySeven,
		First_12am,
		First_1am,
		First_2am,
		First_3am,
		First_4am,
		First_5am,
		First_6am,
		First_7am,
		First_8am,
		First_9am,
		First_10am,
		First_11am,
		First_12pm,
		First_1pm,
		First_2pm,
		First_3pm,
		First_4pm,
		First_5pm,
		First_6pm,
		First_7pm,
		First_8pm,
		First_9pm,
		First_10pm,
		First_11pm,
		Second_12am,
		Second_1am,
		Second_2am,
		Second_3am,
		Second_4am,
		Second_5am,
		Second_6am,
		Second_7am,
		Second_8am,
		Second_9am,
		Second_10am,
		Second_11am,
		Second_12pm,
		Second_1pm,
		Second_2pm,
		Second_3pm,
		Second_4pm,
		Second_5pm,
		Second_6pm,
		Second_7pm,
		Second_8pm,
		Second_9pm,
		Second_10pm,
		Second_11pm,
		Yesterday,
		Last_Night,
		Today,
		Tonight,
		Tomorrow,
		Tomorrow_Night,
		YesterdayName,
		Last_NightName,
		TodayName,
		TonightName,
		TomorrowName,
		Tomorrow_NightName,
		Next_12_Hours,
		Next_12_to_24_Hours,
		Next_24_to_36_Hours,
		Next_36_to_48_Hours,
		Next_48_to_72_Hours,
		Next_72_to_96_Hours,
		Next_96_to_120_Hours,
		Next_120_to_144_Hours,
		Next_144_to_168_Hours,
		Next_168_to_192_Hours,
		Next_192_to_216_Hours,
		Next_216_to_240_Hours,
		Night,
		Morning,
		Afternoon,
		Evening,
		Next_6_Hours,
		Next_6_to_12_Hours,
		Next_12_to_18_Hours,
		Next_18_to_24_Hours
	}

	public enum DayPart0
	{
		DayMinusOne = 0,
		DayPlusZero = 1,
		DayPlusOne = 2,
		DayPlusTwo = 3,
		DayPlusThree = 4,
		DayPlusFour = 5,
		DayPlusFive = 6,
		DayPlusSix = 7,
		DayPlusSeven = 8,
		DayPlusEight = 9,
		DayPlusNine = 10,
		FirstSunday = 22,
		FirstMonday = 23,
		FirstTuesday = 24,
		FirstWednesday = 25,
		FirstThursday = 26,
		FirstFriday = 27,
		FirstSaturday = 28,
		SecondSunday = 29,
		SecondMonday = 30,
		SecondTuesday = 31,
		SecondWednesday = 32,
		SecondThursday = 33,
		SecondFriday = 34,
		SecondSaturday = 35
	}

	public enum DayPart1
	{
		DayMinusOne = 0,
		DayPlusZero = 1,
		DayPlusOne = 2,
		DayPlusTwo = 3,
		DayPlusThree = 4,
		DayPlusFour = 5,
		DayPlusFive = 6,
		DayPlusSix = 7,
		DayPlusSeven = 8,
		DayPlusEight = 9,
		DayPlusNine = 10,
		FirstSunday = 22,
		FirstMonday = 23,
		FirstTuesday = 24,
		FirstWednesday = 25,
		FirstThursday = 26,
		FirstFriday = 27,
		FirstSaturday = 28,
		SecondSunday = 29,
		SecondMonday = 30,
		SecondTuesday = 31,
		SecondWednesday = 32,
		SecondThursday = 33,
		SecondFriday = 34,
		SecondSaturday = 35
	}

	public enum DayPart2
	{
		DayPlusZero = 1,
		DayPlusOne
	}

	public enum DayPart3
	{
		DayMinusOne,
		DayPlusZero
	}

	public enum DateTimePart0
	{
		HourPlusZero = 36,
		HourPlusOne,
		HourPlusTwo,
		HourPlusThree,
		HourPlusFour,
		HourPlusFive,
		HourPlusSix,
		HourPlusSeven,
		HourPlusEight,
		HourPlusNine,
		HourPlusTen,
		HourPlusEleven,
		HourPlusTwelve,
		HourPlusThirteen,
		HourPlusFourteen,
		HourPlusFifteen,
		HourPlusSixteen,
		HourPlusSeventeen,
		HourPlusEightteen,
		HourPlusNineteen,
		HourPlusTwenty,
		HourPlusTwentyOne,
		HourPlusTwentyTwo,
		HourPlusTwentyThree,
		HourPlusTwentyFour,
		HourPlusTwentyFive,
		HourPlusTwentySix,
		HourPlusTwentySeven,
		HourPlusTwentyEight,
		HourPlusTwentyNine,
		HourPlusThirty,
		HourPlusThirtyOne,
		HourPlusThirtyTwo,
		HourPlusThirtyThree,
		HourPlusThirtyFour,
		HourPlusThirtyFive,
		HourPlusThirtySix,
		HourPlusThirtySeven,
		HourPlusThirtyEight,
		HourPlusThirtyNine,
		HourPlusForty,
		HourPlusFortyOne,
		HourPlusFortyTwo,
		HourPlusFortyThree,
		HourPlusFortyFour,
		HourPlusFortyFive,
		HourPlusFortySix,
		HourPlusFortySeven,
		First_12am,
		First_1am,
		First_2am,
		First_3am,
		First_4am,
		First_5am,
		First_6am,
		First_7am,
		First_8am,
		First_9am,
		First_10am,
		First_11am,
		First_12pm,
		First_1pm,
		First_2pm,
		First_3pm,
		First_4pm,
		First_5pm,
		First_6pm,
		First_7pm,
		First_8pm,
		First_9pm,
		First_10pm,
		First_11pm,
		Second_12am,
		Second_1am,
		Second_2am,
		Second_3am,
		Second_4am,
		Second_5am,
		Second_6am,
		Second_7am,
		Second_8am,
		Second_9am,
		Second_10am,
		Second_11am,
		Second_12pm,
		Second_1pm,
		Second_2pm,
		Second_3pm,
		Second_4pm,
		Second_5pm,
		Second_6pm,
		Second_7pm,
		Second_8pm,
		Second_9pm,
		Second_10pm,
		Second_11p
	}

	public enum DateTimePart1
	{
		Yesterday = 132,
		Last_Night = 133,
		Today = 134,
		Tonight = 135,
		Tomorrow = 136,
		Tomorrow_Night = 137,
		Next_12_Hours = 144,
		Next_12_to_24_Hours = 145,
		Next_24_to_36_Hours = 146,
		Next_36_to_48_Hours = 147,
		Next_48_to_72_Hours = 148,
		Next_72_to_96_Hours = 149,
		Next_96_to_120_Hours = 150,
		Next_120_to_144_Hours = 151,
		Next_144_to_168_Hours = 152,
		Next_168_to_192_Hours = 153,
		Next_192_to_216_Hours = 154,
		Next_216_to_240_Hours = 155
	}

	public enum DateTimePart2
	{
		Yesterday = 132,
		Last_Night = 133,
		Today = 134,
		Tonight = 135,
		Tomorrow = 136,
		Tomorrow_Night = 137,
		Next_12_Hours = 144,
		Next_12_to_24_Hours = 145,
		Next_24_to_36_Hours = 146,
		Next_36_to_48_Hours = 147
	}

	public enum DateTimePart3
	{
		Night = 156,
		Morning,
		Afternoon,
		Evening,
		Next_6_Hours,
		Next_6_to_12_Hours,
		Next_12_to_18_Hours,
		Next_18_to_24_Hours
	}

	public static IDictionary<string, string> BuildDataViewTimes()
	{
		Dictionary<string, string> result = new Dictionary<string, string>();
		DateTime now = DateTime.Now;
		int hour = now.Hour;
		_ = now.Minute;
		_ = now.Second;
		DayOfWeek dayOfWeek = now.DayOfWeek;
		DateTime dt = new DateTime(now.Year, now.Month, now.Day, 0, 0, 0, DateTimeKind.Local);
		DateTime dt2 = dt.Subtract(new TimeSpan(24, 0, 0));
		LoadRelativeDayEntries(dt, result);
		LoadRelativeDayNameEntries(dt, result);
		LoadAbsoluteDayEntries(dt, dayOfWeek, result);
		LoadRelativeHourEntries(dt, hour, result);
		LoadAbsoluteHourEntries(dt, hour, result);
		LoadAbsoluteDaypartEntries(dt2, result);
		LoadAbsoluteDaypartNameEntries(dt2, result);
		LoadAbsolute6hrDaypartEntries(dt, hour, result);
		LoadRelative6hrDaypartEntries(dt, hour, result);
		LoadRelative12hrDaypartEntries(dt, hour, result);
		LoadRelative24hrDaypartEntries(dt, result);
		return result;
	}

	private static void LoadRelativeDayEntries(DateTime dt, Dictionary<string, string> result)
	{
		int num = 0;
		dt = dt.Subtract(new TimeSpan(24, 0, 0));
		for (int i = 0; i < 11; i++)
		{
			TimePeriods timePeriods = (TimePeriods)(num + i);
			string name = Enum.GetName(typeof(TimePeriods), timePeriods);
			result.Add(name, dt.ToString("yyyyMMdd"));
			dt = dt.AddDays(1.0);
		}
	}

	private static void LoadRelativeDayNameEntries(DateTime dt, Dictionary<string, string> result)
	{
		int num = 11;
		dt = dt.Subtract(new TimeSpan(24, 0, 0));
		for (int i = 0; i < 11; i++)
		{
			TimePeriods timePeriods = (TimePeriods)(num + i);
			string name = Enum.GetName(typeof(TimePeriods), timePeriods);
			result.Add(name, dt.DayOfWeek.ToString());
			dt = dt.AddDays(1.0);
		}
	}

	private static void LoadAbsoluteDayEntries(DateTime dt, DayOfWeek dow, Dictionary<string, string> result)
	{
		int num = 22;
		switch (dow)
		{
		case DayOfWeek.Monday:
			num = 23;
			break;
		case DayOfWeek.Tuesday:
			num = 24;
			break;
		case DayOfWeek.Wednesday:
			num = 25;
			break;
		case DayOfWeek.Thursday:
			num = 26;
			break;
		case DayOfWeek.Friday:
			num = 27;
			break;
		case DayOfWeek.Saturday:
			num = 28;
			break;
		}
		int num2 = 0;
		while (num2 < 7)
		{
			TimePeriods timePeriods = (TimePeriods)num;
			result.Add(Enum.GetName(typeof(TimePeriods), timePeriods), dt.ToString("yyyyMMdd"));
			TimePeriods timePeriods2 = (TimePeriods)(num + 7);
			result.Add(Enum.GetName(typeof(TimePeriods), timePeriods2), dt.AddDays(7.0).ToString("yyyyMMdd"));
			if (timePeriods == TimePeriods.FirstSaturday)
			{
				num = 21;
			}
			dt = dt.AddDays(1.0);
			num2++;
			num++;
		}
	}

	private static void LoadRelativeHourEntries(DateTime dt, int hour, Dictionary<string, string> result)
	{
		dt = TimeZoneInfo.ConvertTimeToUtc(dt);
		dt = dt.AddHours(hour);
		dt = TimeZoneInfo.ConvertTimeFromUtc(dt, TimeZoneInfo.Local);
		int num = 36;
		for (int i = 0; i < 48; i++)
		{
			TimePeriods timePeriods = (TimePeriods)(num + i);
			result.Add(Enum.GetName(typeof(TimePeriods), timePeriods), dt.ToString("yyyyMMdd'-'HH'0000'"));
			dt = TimeZoneInfo.ConvertTimeToUtc(dt);
			dt = dt.AddHours(1.0);
			dt = TimeZoneInfo.ConvertTimeFromUtc(dt, TimeZoneInfo.Local);
		}
	}

	private static void LoadAbsoluteHourEntries(DateTime dt, int hour, Dictionary<string, string> result)
	{
		dt = dt.AddHours(hour);
		int num = 84 + hour;
		int num2 = 0;
		while (num2 < 24)
		{
			TimePeriods timePeriods = (TimePeriods)num;
			result.Add(Enum.GetName(typeof(TimePeriods), timePeriods), dt.ToString("yyyyMMdd'-'HH'0000'"));
			TimePeriods timePeriods2 = (TimePeriods)(num + 24);
			result.Add(Enum.GetName(typeof(TimePeriods), timePeriods2), dt.AddDays(1.0).ToString("yyyyMMdd'-'HH'0000'"));
			if (timePeriods == TimePeriods.First_11pm)
			{
				num = 83;
			}
			dt = dt.AddHours(1.0);
			num2++;
			num++;
		}
	}

	private static void LoadAbsoluteDaypartEntries(DateTime dt, Dictionary<string, string> result)
	{
		dt = dt.AddHours(7.0);
		int num = 132;
		for (int i = 0; i < 6; i++)
		{
			TimePeriods timePeriods = (TimePeriods)(num + i);
			result.Add(Enum.GetName(typeof(TimePeriods), timePeriods), dt.ToString("yyyyMMdd'-'HH'0000'"));
			dt = dt.AddHours(12.0);
		}
	}

	private static void LoadAbsoluteDaypartNameEntries(DateTime dt, Dictionary<string, string> result)
	{
		dt = dt.AddHours(7.0);
		int num = 138;
		int result2 = 0;
		for (int i = 0; i < 6; i++)
		{
			TimePeriods timePeriods = (TimePeriods)(num + i);
			string text = dt.DayOfWeek.ToString();
			Math.DivRem(i, 2, out result2);
			if (result2 == 1)
			{
				text += " Night";
			}
			result.Add(Enum.GetName(typeof(TimePeriods), timePeriods), text);
			dt = dt.AddHours(12.0);
		}
	}

	private static void LoadRelative12hrDaypartEntries(DateTime dt, int hour, Dictionary<string, string> result)
	{
		dt = dt.AddHours(7.0);
		if (hour < 5)
		{
			dt = dt.Subtract(new TimeSpan(12, 0, 0));
		}
		if (hour >= 17)
		{
			dt = dt.AddHours(12.0);
		}
		int num = 144;
		for (int i = 0; i < 4; i++)
		{
			TimePeriods timePeriods = (TimePeriods)(num + i);
			result.Add(Enum.GetName(typeof(TimePeriods), timePeriods), dt.ToString("yyyyMMdd'-'HH'0000'"));
			dt = dt.AddHours(12.0);
		}
	}

	private static void LoadRelative24hrDaypartEntries(DateTime dt, Dictionary<string, string> result)
	{
		dt = dt.AddHours(7.0);
		dt = dt.AddDays(2.0);
		int num = 148;
		for (int i = 0; i < 8; i++)
		{
			TimePeriods timePeriods = (TimePeriods)(num + i);
			result.Add(Enum.GetName(typeof(TimePeriods), timePeriods), dt.ToString("yyyyMMdd'-'HH'0000'"));
			dt = dt.AddDays(1.0);
		}
	}

	private static void LoadAbsolute6hrDaypartEntries(DateTime dt, int hour, Dictionary<string, string> result)
	{
		dt = dt.AddHours(1.0);
		int num = 156;
		for (int i = 0; i < 4; i++)
		{
			TimePeriods timePeriods = (TimePeriods)(num + i);
			result.Add(Enum.GetName(typeof(TimePeriods), timePeriods), dt.ToString("yyyyMMdd'-'HH'0000'"));
			dt = dt.AddHours(6.0);
		}
	}

	private static void LoadRelative6hrDaypartEntries(DateTime dt, int hour, Dictionary<string, string> result)
	{
		dt = dt.AddHours(1.0);
		if (hour >= 5 && hour < 11)
		{
			dt = dt.AddHours(6.0);
		}
		else if (hour >= 11 && hour < 17)
		{
			dt = dt.AddHours(12.0);
		}
		else if (hour >= 17 && hour < 23)
		{
			dt = dt.AddHours(18.0);
		}
		int num = 160;
		for (int i = 0; i < 4; i++)
		{
			TimePeriods timePeriods = (TimePeriods)(num + i);
			result.Add(Enum.GetName(typeof(TimePeriods), timePeriods), dt.ToString("yyyyMMdd'-'HH'0000'"));
			dt = dt.AddHours(6.0);
		}
	}
}
