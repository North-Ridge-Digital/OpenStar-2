using System;

namespace TWC.Util.Performance.Lite;

public class TimeSpanInSecondsCalculator : ICalculator<TimeSpan>
{
	public TimeSpan Zero()
	{
		return default(TimeSpan);
	}

	public TimeSpan Add(TimeSpan a, TimeSpan b)
	{
		return a + b;
	}

	public TimeSpan Subtract(TimeSpan a, TimeSpan b)
	{
		return a - b;
	}

	public TimeSpan Divide(TimeSpan a, TimeSpan b)
	{
		return TimeSpan.FromSeconds(a.TotalSeconds / b.TotalSeconds);
	}

	public TimeSpan Multiply(TimeSpan a, TimeSpan b)
	{
		return TimeSpan.FromSeconds(a.TotalSeconds * b.TotalSeconds);
	}

	public TimeSpan UintToT(uint a)
	{
		return TimeSpan.FromSeconds(a);
	}

	public TimeSpan IntToT(int a)
	{
		return TimeSpan.FromSeconds(a);
	}

	public TimeSpan FloatToT(float a)
	{
		return TimeSpan.FromSeconds(a);
	}

	public TimeSpan DoubleToT(double a)
	{
		return TimeSpan.FromSeconds(a);
	}

	public double TToDouble(TimeSpan a)
	{
		return a.TotalSeconds;
	}
}
