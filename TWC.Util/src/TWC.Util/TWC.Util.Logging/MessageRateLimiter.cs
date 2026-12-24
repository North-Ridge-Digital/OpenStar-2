using System;
using TWC.Util.Performance.Lite;

namespace TWC.Util.Logging;

public class MessageRateLimiter : MovingAverage<TimeSpan, TimeSpanInSecondsCalculator>, IMessageRateLimiter
{
	private DateTime? lastWrite = null;

	public DateTime? LastWrite
	{
		get
		{
			return lastWrite;
		}
		set
		{
			lastWrite = value;
		}
	}

	public TimeSpan CutOffFreq { get; set; }

	public MessageRateLimiter(uint nbrSamples, TimeSpan cutOffFreq)
		: this(nbrSamples, cutOffFreq, null)
	{
	}

	public MessageRateLimiter(uint nbrSamples, TimeSpan cutOffFreq, DateTime? lastWrite)
		: base(nbrSamples)
	{
		LastWrite = lastWrite;
		CutOffFreq = cutOffFreq;
	}

	public void Reset()
	{
		LastWrite = null;
		ClearSamples();
	}

	public void AddEvent()
	{
		AddEvent(DateTime.Now);
	}

	public void AddEvent(DateTime thisWrite)
	{
		if (LastWrite.HasValue)
		{
			AddSample(thisWrite - LastWrite.Value);
		}
		LastWrite = thisWrite;
	}

	public bool AtCutOffFreq()
	{
		if (samples.Count != 0)
		{
			return base.Average <= CutOffFreq;
		}
		return false;
	}

	public bool UpdateAndCheck()
	{
		AddEvent();
		return !AtCutOffFreq();
	}
}
