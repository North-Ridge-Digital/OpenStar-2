using System;
using System.Diagnostics;

namespace TWC.Util.Performance;

public class ElapsedTimer
{
	private PerformanceCounter counter;

	public ElapsedTimer(string counterName, string counterCategory)
	{
		PerformanceCounterManager instance = PerformanceCounterManager.Instance;
		counter = instance.GetCounter(counterName, counterCategory);
	}

	public ElapsedTimer()
	{
		throw new ArgumentException("This class does not support the default constructor");
	}

	public virtual void Reset()
	{
		counter.RawValue = Stopwatch.GetTimestamp();
	}

	public virtual CounterSample GetSample()
	{
		return counter.NextSample();
	}

	public virtual long GetValue()
	{
		CounterSample sample = GetSample();
		return (sample.CounterTimeStamp - counter.RawValue) / sample.CounterFrequency;
	}
}
