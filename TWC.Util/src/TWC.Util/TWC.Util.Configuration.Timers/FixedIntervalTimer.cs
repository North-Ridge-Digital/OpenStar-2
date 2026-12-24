using System;
using System.ComponentModel;
using System.Xml.Serialization;
using TWC.Util.Timers;

namespace TWC.Util.Configuration.Timers;

[Description("A timer that fires on a fixed interval.")]
public class FixedIntervalTimer : Timer
{
	private bool repeat = true;

	private TimeSpan frequency = TimeSpan.FromMinutes(1.0);

	[XmlIgnore]
	[Description("The frequency at which the timer fires.")]
	public TimeSpan Frequency
	{
		get
		{
			return frequency;
		}
		set
		{
			frequency = value;
		}
	}

	[Browsable(false)]
	[Description("The frequency (in Ticks) at which the timer fires.")]
	public long FrequencyTicks
	{
		get
		{
			return frequency.Ticks;
		}
		set
		{
			frequency = new TimeSpan(value);
		}
	}

	[Description("Indicates if the timer repeats at the interval or only fires once.")]
	public bool Repeat
	{
		get
		{
			return repeat;
		}
		set
		{
			repeat = value;
		}
	}

	public override AbstractTimer Make()
	{
		return new TWC.Util.Timers.FixedIntervalTimer(frequency, repeat);
	}
}
