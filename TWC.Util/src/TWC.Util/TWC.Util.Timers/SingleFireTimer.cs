using System;

namespace TWC.Util.Timers;

public class SingleFireTimer : AbstractTimer
{
	private DateTime DateTimeToRun;

	public SingleFireTimer(DateTime DateTimeToRun)
	{
		base.Reschedulable = false;
		this.DateTimeToRun = DateTimeToRun;
		base.Description = string.Format("On {0:dddd}, {0:M/dd/yy} at {0:t}", DateTimeToRun);
	}

	protected override void Schedule()
	{
		TimeSpan t = DateTimeToRun - DateTime.Now;
		if (TimeSpan.Compare(t, TimeSpan.Zero) > 0)
		{
			base.Interval = t.TotalMilliseconds;
			return;
		}
		throw new ArgumentException($"The date provided, {DateTimeToRun}, has already passed");
	}
}
