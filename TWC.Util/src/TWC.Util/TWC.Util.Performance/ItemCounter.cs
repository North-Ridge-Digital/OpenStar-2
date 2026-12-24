using System.Diagnostics;

namespace TWC.Util.Performance;

public class ItemCounter
{
	protected PerformanceCounter counter;

	public ItemCounter(string counterName, string counterCategory)
		: this(counterName, counterCategory, "", isReadOnly: false)
	{
	}

	public ItemCounter(string counterName, string counterCategory, string instanceName, bool isReadOnly)
	{
		PerformanceCounterManager instance = PerformanceCounterManager.Instance;
		counter = instance.GetCounter(counterName, counterCategory, instanceName, isReadOnly);
	}

	public virtual void Increment()
	{
		counter.Increment();
	}

	public virtual void IncrementBy(long value)
	{
		counter.IncrementBy(value);
	}

	public virtual void Decrement()
	{
		counter.Decrement();
	}

	public virtual void DecrementBy(long value)
	{
		counter.IncrementBy(-value);
	}

	public virtual long GetValue()
	{
		return counter.RawValue;
	}

	public virtual void SetValue(long newValue)
	{
		counter.RawValue = newValue;
	}

	public virtual CounterSample GetSample()
	{
		return counter.NextSample();
	}

	public void Reset()
	{
		counter.RawValue = 0L;
	}
}
