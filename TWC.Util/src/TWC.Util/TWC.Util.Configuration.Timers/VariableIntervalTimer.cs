using System;
using System.Collections.Generic;
using System.ComponentModel;
using TWC.Util.Timers;

namespace TWC.Util.Configuration.Timers;

[Description("A timer that fires at specified days-of-the-week and times-of-the-day.")]
public class VariableIntervalTimer : Timer
{
	private List<TWC.Util.Timers.VariableIntervalTimer.TimeOfDay> timesOfDay = new List<TWC.Util.Timers.VariableIntervalTimer.TimeOfDay>();

	private List<DayOfWeek> daysOfWeek = new List<DayOfWeek>();

	[Browsable(false)]
	public List<DayOfWeek> DaysOfWeek
	{
		get
		{
			return daysOfWeek;
		}
		set
		{
			daysOfWeek = value;
		}
	}

	[Browsable(false)]
	public List<TWC.Util.Timers.VariableIntervalTimer.TimeOfDay> TimesOfDay
	{
		get
		{
			return timesOfDay;
		}
		set
		{
			timesOfDay = value;
		}
	}

	public override AbstractTimer Make()
	{
		List<System.DayOfWeek> list = new List<System.DayOfWeek>();
		list = daysOfWeek.ConvertAll((DayOfWeek dow) => dow.Day);
		return new TWC.Util.Timers.VariableIntervalTimer(list, timesOfDay);
	}
}
