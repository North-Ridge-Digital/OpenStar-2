using System;
using System.Threading;
using TWC.Util.Logging;

namespace TWC.Util.JobProcessor.Jobs;

public sealed class NullJob : PropertyParamsJob
{
	private TimeSpan sleepDuration;

	public TimeSpan Sleep
	{
		get
		{
			return sleepDuration;
		}
		set
		{
			sleepDuration = value;
			SetAttribute("Sleep", sleepDuration.ToString());
		}
	}

	public NullJob()
		: this(TimeSpan.FromSeconds(10.0))
	{
	}

	public NullJob(uint millisecs)
		: this(TimeSpan.FromSeconds(millisecs))
	{
	}

	public NullJob(int millisecs)
		: this(TimeSpan.FromSeconds(millisecs))
	{
	}

	public NullJob(TimeSpan sleepDuration)
	{
		Sleep = sleepDuration;
	}

	public override void Run(JobContext context)
	{
		base.Run(context);
		Thread.Sleep(sleepDuration);
		Log.Info("NullJob: nothing acomplished");
	}
}
