using System.Diagnostics;

namespace TWC.Util.Performance;

public class PerformanceCounterInterface
{
	public static string TwcHostCategory = "TWC Host";

	public static string TwcCategoryHelp = "TWC Host Performance Monitoring Counters";

	protected PerformanceCounter counter;

	public virtual void Increment(string counterName, string counterCategory)
	{
		PerformanceCounterManager instance = PerformanceCounterManager.Instance;
		counter = instance.GetCounter(counterName, counterCategory);
		counter.Increment();
	}

	public virtual void Increment(string counterName)
	{
		Increment(counterName, TwcHostCategory);
	}

	public virtual void Decrement(string counterName, string counterCategory)
	{
		PerformanceCounterManager instance = PerformanceCounterManager.Instance;
		counter = instance.GetCounter(counterName, counterCategory);
		counter.Decrement();
	}

	public virtual void Decrement(string counterName)
	{
		Decrement(counterName, TwcHostCategory);
	}

	public virtual void ResetET(string counterName, string counterCategory)
	{
		PerformanceCounterManager instance = PerformanceCounterManager.Instance;
		counter = instance.GetCounter(counterName, counterCategory);
		counter.RawValue = Stopwatch.GetTimestamp();
	}

	public virtual void ResetET(string counterName)
	{
		ResetET(counterName, TwcHostCategory);
	}
}
