using System;

namespace TWC.Util.Timers;

public class FixedIntervalTimer : AbstractTimer
{
	private TimeSpan interval;

	public FixedIntervalTimer(TimeSpan interval, bool repeat)
	{
		base.Reschedulable = repeat;
		this.interval = interval;
		base.Description = string.Format("{0} {1} second{2}", repeat ? "Every" : "After", interval.TotalSeconds, (interval.TotalSeconds == 1.0) ? "" : "s");
	}

	protected override void Schedule()
	{
		base.Interval = interval.TotalMilliseconds;
	}
}
